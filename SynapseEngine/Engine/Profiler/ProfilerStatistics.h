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

#pragma once
#include "Engine/SynApi.h"
#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace Syn {

    struct GroupTiming;

    struct SYN_API TimingStats {
        uint32_t sampleCount = 0;
        double lastMs = 0.0;
        double meanMs = 0.0;
        double stdDevMs = 0.0;
        double minMs = 0.0;
        double maxMs = 0.0;
        double p50Ms = 0.0;
        double p80Ms = 0.0;
        double p95Ms = 0.0;
        double p99Ms = 0.0;
    };

    class SYN_API RollingSampleBuffer {
    public:
        explicit RollingSampleBuffer(uint32_t capacity = 1000);

        void SetCapacity(uint32_t capacity);
        void Clear();
        void Push(double valueMs);

        uint32_t GetCount() const { return _count; }
        uint32_t GetCapacity() const { return _capacity; }
        double GetLast() const { return _lastValue; }

        TimingStats ComputeStats() const;

    private:
        uint32_t _capacity = 1000;
        uint32_t _writeIndex = 0;
        uint32_t _count = 0;
        double _lastValue = 0.0;
        std::vector<double> _samples;
    };

    enum class ProfilerCaptureState : uint8_t {
        Idle = 0,
        Warmup,
        Capturing,
        Completed
    };

    struct SYN_API ProfilerCaptureStatus {
        ProfilerCaptureState state = ProfilerCaptureState::Idle;
        uint32_t warmupFrames = 60;
        uint32_t targetFrames = 1000;
        uint32_t currentWarmup = 0;
        uint32_t capturedFrames = 0;
    };

    struct SYN_API EntryStatsSnapshot {
        std::string name;
        float lastStartOffsetMs = 0.0f;
        TimingStats stats;
    };

    struct SYN_API GroupStatsSnapshot {
        std::string name;
        TimingStats stats;
        std::vector<EntryStatsSnapshot> entries;
    };

    struct SYN_API ProfilerStatsSnapshot {
        uint64_t generation = 0;
        uint32_t windowCapacity = 1000;
        uint32_t recordedFrames = 0;
        ProfilerCaptureStatus capture;
        TimingStats totalStats;
        std::vector<GroupStatsSnapshot> groups;
    };

    class SYN_API ProfilerHistory {
    public:
        explicit ProfilerHistory(uint32_t windowCapacity = 1000);

        void SetWindowCapacity(uint32_t capacity);
        uint32_t GetWindowCapacity() const;

        void Reset();
        void StartCapture(uint32_t warmupFrames, uint32_t targetFrames);
        void CancelCapture();
        bool ConsumeCaptureCompletedFlag();

        ProfilerCaptureStatus GetCaptureStatus() const;
        uint64_t GetGeneration() const;

        void RecordFrame(const std::vector<GroupTiming>& frameGroups);
        ProfilerStatsSnapshot BuildSnapshot() const;

        static std::string FormatTerminalReport(const ProfilerStatsSnapshot& snapshot, const std::string& title);
        static std::string FormatCsvReport(const ProfilerStatsSnapshot& snapshot, const std::string& domainName, bool includeHeader = true);

    private:
        struct EntryRecord {
            std::string name;
            float lastStartOffsetMs = 0.0f;
            bool touchedThisFrame = false;
            RollingSampleBuffer buffer;
        };

        struct GroupRecord {
            std::string name;
            bool touchedThisFrame = false;
            RollingSampleBuffer buffer;
            std::vector<EntryRecord> entries;
            std::unordered_map<std::string, size_t> entryLookup;
        };

        void ClearSamplesLocked();

    private:
        mutable std::mutex _mutex;
        uint64_t _generation = 1;
        uint32_t _windowCapacity = 1000;
        uint32_t _recordedFrames = 0;
        ProfilerCaptureStatus _capture;
        bool _captureJustCompleted = false;

        RollingSampleBuffer _totalBuffer;
        std::vector<GroupRecord> _groups;
        std::unordered_map<std::string, size_t> _groupLookup;
    };

}
