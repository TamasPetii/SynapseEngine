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

#include "DefaultGpuProfiler.h"

namespace Syn {

    DefaultGpuProfiler::DefaultGpuProfiler(uint32_t framesInFlight, float timestampPeriod)
        : _framesInFlight(framesInFlight),
        _timestampPeriod(timestampPeriod)
    {
        _pools.resize(framesInFlight);
        _activeMeasurements.resize(framesInFlight);
        _resolvedTimings.resize(framesInFlight);
        _queryCounters.resize(framesInFlight, 0);

        for (uint32_t i = 0; i < framesInFlight; ++i) {
            _pools[i] = std::make_unique<Vk::TimestampQueryPool>(MAX_QUERIES_PER_FRAME);
        }
    }

    void DefaultGpuProfiler::BeginFrame(VkCommandBuffer cmd, uint32_t frameIndex) {
        _queryCounters[frameIndex] = 0;
        _activeMeasurements[frameIndex].clear();
        _pools[frameIndex]->Reset(cmd, 0, MAX_QUERIES_PER_FRAME);
    }

    uint32_t DefaultGpuProfiler::StartPass(VkCommandBuffer cmd, uint32_t frameIndex, const std::string& groupName, const std::string& name) {
        uint32_t startId = _queryCounters[frameIndex]++;

        _pools[frameIndex]->WriteTimestamp(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, startId);
        _activeMeasurements[frameIndex].push_back({ groupName, name, startId, 0 });
        return static_cast<uint32_t>(_activeMeasurements[frameIndex].size() - 1);
    }

    void DefaultGpuProfiler::EndPass(VkCommandBuffer cmd, uint32_t frameIndex, uint32_t measurementIndex) {
        uint32_t endId = _queryCounters[frameIndex]++;

        _pools[frameIndex]->WriteTimestamp(cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, endId);
        _activeMeasurements[frameIndex][measurementIndex].endQueryId = endId;
    }

    void DefaultGpuProfiler::ResolveFrame(uint32_t frameIndex) {
        auto& measurements = _activeMeasurements[frameIndex];
        if (measurements.empty()) return;

        uint32_t totalQueries = _queryCounters[frameIndex];
        std::vector<uint64_t> results(totalQueries);

        if (_pools[frameIndex]->GetResults(0, totalQueries, results, false)) {
            auto& timings = _resolvedTimings[frameIndex];
            timings.clear();

            uint64_t frameStartTick = results[measurements.front().startQueryId];
            for (const auto& m : measurements) {
                if (results[m.startQueryId] < frameStartTick) {
                    frameStartTick = results[m.startQueryId];
                }
            }

            GroupTiming* currentGroup = nullptr;
            const double tickToMs = static_cast<double>(_timestampPeriod) / 1000000.0;

            for (const auto& m : measurements) {
                const uint64_t startTick = results[m.startQueryId];
                const uint64_t endTick = results[m.endQueryId];

                const double ms = (endTick >= startTick)
                    ? static_cast<double>(endTick - startTick) * tickToMs
                    : 0.0;
                const float offsetMs = (startTick >= frameStartTick)
                    ? static_cast<float>(static_cast<double>(startTick - frameStartTick) * tickToMs)
                    : 0.0f;

                if (currentGroup == nullptr || currentGroup->name != m.groupName) {
                    auto it = std::find_if(timings.begin(), timings.end(),
                        [&](const GroupTiming& g) { return g.name == m.groupName; });

                    if (it != timings.end()) {
                        currentGroup = &(*it);
                    }
                    else {
                        timings.push_back({ m.groupName, 0.0f, {} });
                        currentGroup = &timings.back();
                    }
                }

                auto entryIt = std::find_if(currentGroup->entries.begin(), currentGroup->entries.end(),
                    [&](const ProfilerEntry& e) { return e.name == m.entryName; });

                if (entryIt != currentGroup->entries.end()) {
                    entryIt->timeMs += static_cast<float>(ms);
                }
                else {
                    currentGroup->entries.push_back({ m.entryName, static_cast<float>(ms), offsetMs });
                }

                currentGroup->totalTimeMs += static_cast<float>(ms);
            }

            _history.RecordFrame(timings);
        }
    }

    const std::vector<GroupTiming>& DefaultGpuProfiler::GetTimings(uint32_t frameIndex) const {
        return _resolvedTimings[frameIndex];
    }
}