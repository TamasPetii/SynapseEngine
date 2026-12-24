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
#include "ProfilerStatistics.h"
#include <string>
#include <unordered_map>
#include <format>
#include <vector>

namespace Syn 
{
    struct SYN_API ProfilerEntry {
        std::string name;
        float timeMs = 0.0f;
        float startOffsetMs = 0.0f;
    };

    struct SYN_API GroupTiming {
        std::string name;
        float totalTimeMs = 0.0f;
        std::vector<ProfilerEntry> entries;
    };

    class SYN_API IProfiler {
    public:
        virtual ~IProfiler() = default;

        virtual void ResolveFrame(uint32_t frameIndex) = 0;
        virtual const std::vector<GroupTiming>& GetTimings(uint32_t frameIndex) const = 0;
        virtual std::string GenerateReport(uint32_t frameIndex, const std::string& title) const;

        ProfilerHistory& GetHistory() { return _history; }
        const ProfilerHistory& GetHistory() const { return _history; }

        void SetHistoryWindowSize(uint32_t windowSize) { _history.SetWindowCapacity(windowSize); }
        uint32_t GetHistoryWindowSize() const { return _history.GetWindowCapacity(); }
        void ResetHistory() { _history.Reset(); }
        void StartCapture(uint32_t warmupFrames, uint32_t targetFrames) { _history.StartCapture(warmupFrames, targetFrames); }
        void CancelCapture() { _history.CancelCapture(); }

        ProfilerStatsSnapshot BuildStatsSnapshot() const { return _history.BuildSnapshot(); }
        std::string GenerateStatsReport(const std::string& title) const;
        std::string GenerateCsvReport(const std::string& domainName, bool includeHeader = true) const;

    protected:
        ProfilerHistory _history;
    };

}