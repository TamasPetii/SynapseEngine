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

#include "SystemMemoryCollector.h"

#if defined(_WIN32)
    #include <windows.h>
    #include <psapi.h>
#elif defined(__linux__)
    #include <fstream>
    #include <sstream>
    #include <string>
#endif

namespace Syn
{
    void SystemMemoryCollector::Collect(MemorySnapshot& outSnapshot) const
    {
        auto& summary = outSnapshot.summary;

#if defined(_WIN32)
        PROCESS_MEMORY_COUNTERS_EX pmc{};
        pmc.cb = sizeof(pmc);
        if (K32GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc), sizeof(pmc))) {
            summary.processWorkingSetBytes = static_cast<uint64_t>(pmc.WorkingSetSize);
            summary.processPrivateBytes = static_cast<uint64_t>(pmc.PrivateUsage);
            summary.processPeakWorkingSetBytes = static_cast<uint64_t>(pmc.PeakWorkingSetSize);
        }

        MEMORYSTATUSEX memStatus{};
        memStatus.dwLength = sizeof(memStatus);
        if (GlobalMemoryStatusEx(&memStatus)) {
            summary.systemTotalRamBytes = static_cast<uint64_t>(memStatus.ullTotalPhys);
            summary.systemAvailableRamBytes = static_cast<uint64_t>(memStatus.ullAvailPhys);
        }
#elif defined(__linux__)
        auto parseProcFile = [](const char* path, const char* key, uint64_t& target) {
            std::ifstream file(path);
            std::string line;
            const size_t keyLen = std::char_traits<char>::length(key);
            while (std::getline(file, line)) {
                if (line.rfind(key, 0) == 0) {
                    std::istringstream iss(line.substr(keyLen));
                    uint64_t kb = 0;
                    if (iss >> kb) target = kb * 1024ull;
                    break;
                }
            }
        };

        parseProcFile("/proc/self/status", "VmRSS:", summary.processWorkingSetBytes);
        parseProcFile("/proc/self/status", "VmData:", summary.processPrivateBytes);
        parseProcFile("/proc/self/status", "VmHWM:", summary.processPeakWorkingSetBytes);
        parseProcFile("/proc/meminfo", "MemTotal:", summary.systemTotalRamBytes);
        parseProcFile("/proc/meminfo", "MemAvailable:", summary.systemAvailableRamBytes);
#endif
    }
}
