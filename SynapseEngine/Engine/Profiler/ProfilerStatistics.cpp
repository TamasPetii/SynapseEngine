// Copyright (C) 2026 Tamás Péter
// This file is part of SynapseEngine.
//
// SynapseEngine is free software: you can redistribute it and/or modify
// it under the terms of the GNU Affero General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// SynapseEngine is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License
// along with SynapseEngine. If not, see <https://www.gnu.org/licenses/>.

#include "ProfilerStatistics.h"
#include "IProfiler.h"
#include <algorithm>
#include <cmath>
#include <format>
#include <numeric>

namespace Syn {

    namespace {
        constexpr uint32_t kMinWindowCapacity = 10;
        constexpr uint32_t kMaxWindowCapacity = 20000;

        double ComputePercentileSorted(const std::vector<double>& sorted, double percentile) {
            if (sorted.empty()) return 0.0;
            if (sorted.size() == 1) return sorted[0];

            const double clamped = std::clamp(percentile, 0.0, 1.0);
            const double rank = clamped * static_cast<double>(sorted.size() - 1);
            const size_t lowerIdx = static_cast<size_t>(std::floor(rank));
            const size_t upperIdx = static_cast<size_t>(std::ceil(rank));
            const double frac = rank - static_cast<double>(lowerIdx);
            return sorted[lowerIdx] + (sorted[upperIdx] - sorted[lowerIdx]) * frac;
        }

        std::string EscapeCsvField(const std::string& text) {
            if (text.find_first_of(",\"\n\r") == std::string::npos) {
                return text;
            }
            std::string escaped = "\"";
            for (char c : text) {
                if (c == '"') escaped += "\"\"";
                else escaped += c;
            }
            escaped += '"';
            return escaped;
        }

        std::string TruncateLabel(const std::string& text, size_t maxWidth) {
            if (text.size() <= maxWidth) return text;
            if (maxWidth <= 3) return text.substr(0, maxWidth);
            return text.substr(0, maxWidth - 3) + "...";
        }
    }

    RollingSampleBuffer::RollingSampleBuffer(uint32_t capacity) {
        SetCapacity(capacity);
    }

    void RollingSampleBuffer::SetCapacity(uint32_t capacity) {
        _capacity = std::clamp(capacity, kMinWindowCapacity, kMaxWindowCapacity);
        _samples.assign(_capacity, 0.0);
        _writeIndex = 0;
        _count = 0;
        _lastValue = 0.0;
    }

    void RollingSampleBuffer::Clear() {
        _writeIndex = 0;
        _count = 0;
        _lastValue = 0.0;
    }

    void RollingSampleBuffer::Push(double valueMs) {
        if (_samples.empty()) return;
        _samples[_writeIndex] = valueMs;
        _writeIndex = (_writeIndex + 1) % _capacity;
        if (_count < _capacity) {
            ++_count;
        }
        _lastValue = valueMs;
    }

    TimingStats RollingSampleBuffer::ComputeStats() const {
        TimingStats stats;
        stats.sampleCount = _count;
        stats.lastMs = _lastValue;
        if (_count == 0) {
            return stats;
        }

        std::vector<double> sorted;
        sorted.reserve(_count);
        if (_count < _capacity) {
            sorted.insert(sorted.end(), _samples.begin(), _samples.begin() + _count);
        } else {
            sorted.insert(sorted.end(), _samples.begin(), _samples.end());
        }

        double sum = 0.0;
        for (double v : sorted) {
            sum += v;
        }
        const double mean = sum / static_cast<double>(_count);

        double sqDiffSum = 0.0;
        for (double v : sorted) {
            const double diff = v - mean;
            sqDiffSum += diff * diff;
        }
        const double variance = (_count > 1)
            ? (sqDiffSum / static_cast<double>(_count - 1))
            : 0.0;

        std::sort(sorted.begin(), sorted.end());

        stats.meanMs = mean;
        stats.stdDevMs = std::sqrt(std::max(0.0, variance));
        stats.minMs = sorted.front();
        stats.maxMs = sorted.back();
        stats.p50Ms = ComputePercentileSorted(sorted, 0.50);
        stats.p80Ms = ComputePercentileSorted(sorted, 0.80);
        stats.p95Ms = ComputePercentileSorted(sorted, 0.95);
        stats.p99Ms = ComputePercentileSorted(sorted, 0.99);
        return stats;
    }

    ProfilerHistory::ProfilerHistory(uint32_t windowCapacity)
        : _windowCapacity(std::clamp(windowCapacity, kMinWindowCapacity, kMaxWindowCapacity))
        , _totalBuffer(_windowCapacity)
    {
    }

    void ProfilerHistory::SetWindowCapacity(uint32_t capacity) {
        std::lock_guard<std::mutex> lock(_mutex);
        const uint32_t clamped = std::clamp(capacity, kMinWindowCapacity, kMaxWindowCapacity);
        if (clamped == _windowCapacity && _capture.state == ProfilerCaptureState::Idle) {
            return;
        }
        _windowCapacity = clamped;
        _capture.state = ProfilerCaptureState::Idle;
        _capture.currentWarmup = 0;
        _capture.capturedFrames = 0;
        _captureJustCompleted = false;
        ClearSamplesLocked();
        ++_generation;
    }

    uint32_t ProfilerHistory::GetWindowCapacity() const {
        std::lock_guard<std::mutex> lock(_mutex);
        return _windowCapacity;
    }

    void ProfilerHistory::Reset() {
        std::lock_guard<std::mutex> lock(_mutex);
        _capture.state = ProfilerCaptureState::Idle;
        _capture.currentWarmup = 0;
        _capture.capturedFrames = 0;
        _captureJustCompleted = false;
        ClearSamplesLocked();
        ++_generation;
    }

    void ProfilerHistory::StartCapture(uint32_t warmupFrames, uint32_t targetFrames) {
        std::lock_guard<std::mutex> lock(_mutex);
        _capture.warmupFrames = warmupFrames;
        _capture.targetFrames = std::clamp(targetFrames, kMinWindowCapacity, kMaxWindowCapacity);
        _capture.currentWarmup = 0;
        _capture.capturedFrames = 0;
        _captureJustCompleted = false;

        ClearSamplesLocked();
        if (_capture.targetFrames > _windowCapacity) {
            _totalBuffer.SetCapacity(_capture.targetFrames);
        }
        _capture.state = (warmupFrames > 0) ? ProfilerCaptureState::Warmup : ProfilerCaptureState::Capturing;
        ++_generation;
    }

    void ProfilerHistory::CancelCapture() {
        std::lock_guard<std::mutex> lock(_mutex);
        _capture.state = ProfilerCaptureState::Idle;
        _capture.currentWarmup = 0;
        _capture.capturedFrames = 0;
        _captureJustCompleted = false;
        ++_generation;
    }

    bool ProfilerHistory::ConsumeCaptureCompletedFlag() {
        std::lock_guard<std::mutex> lock(_mutex);
        const bool completed = _captureJustCompleted;
        _captureJustCompleted = false;
        return completed;
    }

    ProfilerCaptureStatus ProfilerHistory::GetCaptureStatus() const {
        std::lock_guard<std::mutex> lock(_mutex);
        return _capture;
    }

    uint64_t ProfilerHistory::GetGeneration() const {
        std::lock_guard<std::mutex> lock(_mutex);
        return _generation;
    }

    void ProfilerHistory::ClearSamplesLocked() {
        const uint32_t activeCap = (_capture.state == ProfilerCaptureState::Warmup || _capture.state == ProfilerCaptureState::Capturing)
            ? _capture.targetFrames
            : _windowCapacity;
        _recordedFrames = 0;
        _totalBuffer.SetCapacity(activeCap);
        _groups.clear();
        _groupLookup.clear();
    }

    void ProfilerHistory::RecordFrame(const std::vector<GroupTiming>& frameGroups) {
        std::lock_guard<std::mutex> lock(_mutex);

        // Freeze recorded statistics once a benchmark capture session completes
        if (_capture.state == ProfilerCaptureState::Completed) {
            return;
        }

        // Discard warmup frames so GPU clocks and caches stabilize
        if (_capture.state == ProfilerCaptureState::Warmup) {
            ++_capture.currentWarmup;
            if (_capture.currentWarmup >= _capture.warmupFrames) {
                ClearSamplesLocked();
                _capture.state = ProfilerCaptureState::Capturing;
            }
            return;
        }

        for (auto& g : _groups) {
            g.touchedThisFrame = false;
            for (auto& e : g.entries) {
                e.touchedThisFrame = false;
            }
        }

        const uint32_t activeCap = (_capture.state == ProfilerCaptureState::Capturing)
            ? _capture.targetFrames
            : _windowCapacity;
        const uint32_t priorFrames = std::min(_recordedFrames, activeCap);
        double frameTotalMs = 0.0;

        for (const auto& rawGroup : frameGroups) {
            frameTotalMs += static_cast<double>(rawGroup.totalTimeMs);

            auto gIt = _groupLookup.find(rawGroup.name);
            size_t gIdx = 0;
            if (gIt == _groupLookup.end()) {
                gIdx = _groups.size();
                _groupLookup.emplace(rawGroup.name, gIdx);
                GroupRecord rec;
                rec.name = rawGroup.name;
                rec.buffer.SetCapacity(activeCap);
                for (uint32_t pad = 0; pad < priorFrames; ++pad) {
                    rec.buffer.Push(0.0);
                }
                _groups.push_back(std::move(rec));
            } else {
                gIdx = gIt->second;
            }

            GroupRecord& groupRec = _groups[gIdx];
            groupRec.touchedThisFrame = true;
            groupRec.buffer.Push(static_cast<double>(rawGroup.totalTimeMs));

            for (const auto& rawEntry : rawGroup.entries) {
                auto eIt = groupRec.entryLookup.find(rawEntry.name);
                size_t eIdx = 0;
                if (eIt == groupRec.entryLookup.end()) {
                    eIdx = groupRec.entries.size();
                    groupRec.entryLookup.emplace(rawEntry.name, eIdx);
                    EntryRecord eRec;
                    eRec.name = rawEntry.name;
                    eRec.buffer.SetCapacity(activeCap);
                    for (uint32_t pad = 0; pad < priorFrames; ++pad) {
                        eRec.buffer.Push(0.0);
                    }
                    groupRec.entries.push_back(std::move(eRec));
                } else {
                    eIdx = eIt->second;
                }

                EntryRecord& entryRec = groupRec.entries[eIdx];
                entryRec.touchedThisFrame = true;
                entryRec.lastStartOffsetMs = rawEntry.startOffsetMs;
                entryRec.buffer.Push(static_cast<double>(rawEntry.timeMs));
            }
        }

        // Backfill untouched passes/groups with 0.0 so sample counts stay aligned
        for (auto& g : _groups) {
            if (!g.touchedThisFrame) {
                g.buffer.Push(0.0);
            }
            for (auto& e : g.entries) {
                if (!e.touchedThisFrame) {
                    e.buffer.Push(0.0);
                }
            }
        }

        _totalBuffer.Push(frameTotalMs);
        ++_recordedFrames;

        if (_capture.state == ProfilerCaptureState::Capturing) {
            ++_capture.capturedFrames;
            if (_capture.capturedFrames >= _capture.targetFrames) {
                _capture.state = ProfilerCaptureState::Completed;
                _captureJustCompleted = true;
            }
        }
    }

    ProfilerStatsSnapshot ProfilerHistory::BuildSnapshot() const {
        std::lock_guard<std::mutex> lock(_mutex);

        ProfilerStatsSnapshot snap;
        snap.generation = _generation;
        snap.windowCapacity = (_capture.state == ProfilerCaptureState::Warmup ||
                               _capture.state == ProfilerCaptureState::Capturing ||
                               _capture.state == ProfilerCaptureState::Completed)
            ? _capture.targetFrames
            : _windowCapacity;
        snap.recordedFrames = _totalBuffer.GetCount();
        snap.capture = _capture;
        snap.totalStats = _totalBuffer.ComputeStats();

        snap.groups.reserve(_groups.size());
        for (const auto& g : _groups) {
            GroupStatsSnapshot gs;
            gs.name = g.name;
            gs.stats = g.buffer.ComputeStats();
            gs.entries.reserve(g.entries.size());
            for (const auto& e : g.entries) {
                EntryStatsSnapshot es;
                es.name = e.name;
                es.lastStartOffsetMs = e.lastStartOffsetMs;
                es.stats = e.buffer.ComputeStats();
                gs.entries.push_back(std::move(es));
            }
            snap.groups.push_back(std::move(gs));
        }

        return snap;
    }

    std::string ProfilerHistory::FormatTerminalReport(const ProfilerStatsSnapshot& snapshot, const std::string& title) {
        if (snapshot.groups.empty() || snapshot.recordedFrames == 0) {
            return {};
        }

        const std::string cReset  = "\033[0m";
        const std::string cBold   = "\033[1m";
        const std::string cCyan   = "\033[38;5;45m";
        const std::string cBlue   = "\033[38;5;33m";
        const std::string cGreen  = "\033[38;5;40m";
        const std::string cYellow = "\033[38;5;220m";
        const std::string cRed    = "\033[38;5;196m";
        const std::string cGray   = "\033[38;5;244m";

        const double totalMean = snapshot.totalStats.meanMs;
        const std::string modeTag = (snapshot.capture.state == ProfilerCaptureState::Completed)
            ? std::format("CAPTURED N={}", snapshot.recordedFrames)
            : std::format("N={}/{}", snapshot.recordedFrames, snapshot.windowCapacity);
        const std::string headerTitle = std::format("{} SUMMARY ({})", title, modeTag);

        const std::string border = std::format(
            "{}{}+----------------------------------------------------+-----------+---------+---------+---------+---------+---------+{}\n",
            cBold, cCyan, cReset
        );

        std::string report = "\n";
        report += border;
        report += std::format(
            "{}| {}{:<50}{} {}| {}{:>9}{} {}| {}{:>7}{} {}| {}{:>7}{} {}| {}{:>7}{} {}| {}{:>7}{} {}| {}{:>7}{} {}|{}\n",
            cCyan, cBold, TruncateLabel(headerTitle, 50), cReset,
            cCyan, cBold, "Mean (ms)", cReset,
            cCyan, cBold, "StdDev", cReset,
            cCyan, cBold, "P50", cReset,
            cCyan, cBold, "P80", cReset,
            cCyan, cBold, "P95", cReset,
            cCyan, cBold, "% Tot", cReset,
            cCyan, cReset
        );
        report += border;

        for (size_t i = 0; i < snapshot.groups.size(); ++i) {
            const auto& group = snapshot.groups[i];
            const double groupPct = (totalMean > 0.0) ? ((group.stats.meanMs / totalMean) * 100.0) : 0.0;

            report += std::format(
                "{}| {}{:<50}{} {}| {}{:>9.3f}{} {}| {}{:>7.3f}{} {}| {}{:>7.3f}{} {}| {}{:>7.3f}{} {}| {}{:>7.3f}{} {}| {}{:>6.1f}%{} {}|{}\n",
                cCyan, cBold, TruncateLabel(group.name, 50), cReset,
                cCyan, cYellow, group.stats.meanMs, cReset,
                cCyan, cGray, group.stats.stdDevMs, cReset,
                cCyan, cYellow, group.stats.p50Ms, cReset,
                cCyan, cYellow, group.stats.p80Ms, cReset,
                cCyan, cYellow, group.stats.p95Ms, cReset,
                cCyan, cBlue, groupPct, cReset,
                cCyan, cReset
            );

            for (size_t j = 0; j < group.entries.size(); ++j) {
                const auto& entry = group.entries[j];
                const bool isLast = (j == group.entries.size() - 1);
                const std::string branch = isLast ? "\\- " : "|- ";
                const double entryPct = (totalMean > 0.0) ? ((entry.stats.meanMs / totalMean) * 100.0) : 0.0;

                std::string timeColor = cGreen;
                if (entry.stats.meanMs < 0.01) timeColor = cGray;
                else if (entry.stats.meanMs > 1.0) timeColor = cRed;

                report += std::format(
                    "{}|   {}{}{:<45}{} {}| {}{:>9.3f}{} {}| {}{:>7.3f}{} {}| {}{:>7.3f}{} {}| {}{:>7.3f}{} {}| {}{:>7.3f}{} {}| {}{:>6.1f}%{} {}|{}\n",
                    cCyan, cGray, branch, TruncateLabel(entry.name, 45), cReset,
                    cCyan, timeColor, entry.stats.meanMs, cReset,
                    cCyan, cGray, entry.stats.stdDevMs, cReset,
                    cCyan, timeColor, entry.stats.p50Ms, cReset,
                    cCyan, timeColor, entry.stats.p80Ms, cReset,
                    cCyan, timeColor, entry.stats.p95Ms, cReset,
                    cCyan, cGray, entryPct, cReset,
                    cCyan, cReset
                );
            }

            if (i + 1 < snapshot.groups.size()) {
                report += std::format(
                    "{}|                                                    |           |         |         |         |         |         |{}\n",
                    cCyan, cReset
                );
            }
        }

        report += border;
        report += std::format(
            "{}| {}{:<50}{} {}| {}{:>9.3f}{} {}| {}{:>7.3f}{} {}| {}{:>7.3f}{} {}| {}{:>7.3f}{} {}| {}{:>7.3f}{} {}| {}{:>6.1f}%{} {}|{}\n",
            cCyan, cBold, TruncateLabel("TOTAL " + title + " TIME", 50), cReset,
            cCyan, cBold + cYellow, snapshot.totalStats.meanMs, cReset,
            cCyan, cBold + cGray, snapshot.totalStats.stdDevMs, cReset,
            cCyan, cBold + cYellow, snapshot.totalStats.p50Ms, cReset,
            cCyan, cBold + cYellow, snapshot.totalStats.p80Ms, cReset,
            cCyan, cBold + cYellow, snapshot.totalStats.p95Ms, cReset,
            cCyan, cBold + cBlue, 100.0, cReset,
            cCyan, cReset
        );
        report += border;

        return report;
    }

    std::string ProfilerHistory::FormatCsvReport(const ProfilerStatsSnapshot& snapshot, const std::string& domainName, bool includeHeader) {
        std::string csv;
        if (includeHeader) {
            csv += "Domain,Group,Pass,Samples,Last_ms,Mean_ms,StdDev_ms,Min_ms,P50_ms,P80_ms,P95_ms,P99_ms,Max_ms,Pct_Total\n";
        }

        if (snapshot.recordedFrames == 0) {
            return csv;
        }

        const double totalMean = snapshot.totalStats.meanMs;
        auto appendRow = [&](const std::string& group, const std::string& pass, const TimingStats& s) {
            const double pct = (totalMean > 0.0) ? ((s.meanMs / totalMean) * 100.0) : 0.0;
            csv += std::format(
                "{},{},{},{},{:.4f},{:.4f},{:.4f},{:.4f},{:.4f},{:.4f},{:.4f},{:.4f},{:.4f},{:.2f}\n",
                EscapeCsvField(domainName),
                EscapeCsvField(group),
                EscapeCsvField(pass),
                s.sampleCount,
                s.lastMs,
                s.meanMs,
                s.stdDevMs,
                s.minMs,
                s.p50Ms,
                s.p80Ms,
                s.p95Ms,
                s.p99Ms,
                s.maxMs,
                pct
            );
        };

        appendRow("TOTAL", "TOTAL", snapshot.totalStats);
        for (const auto& group : snapshot.groups) {
            appendRow(group.name, "[GROUP_TOTAL]", group.stats);
            for (const auto& entry : group.entries) {
                appendRow(group.name, entry.name, entry.stats);
            }
        }

        return csv;
    }

}
