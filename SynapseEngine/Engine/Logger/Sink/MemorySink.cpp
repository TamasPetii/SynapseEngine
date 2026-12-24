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

#include "MemorySink.h"

namespace Syn
{
    MemorySink::MemorySink(size_t maxHistory)
        : _maxHistory(maxHistory)
    {
    }

    void MemorySink::Log(const LogMessage& msg) {
        std::scoped_lock lock(_mtx);

        _logs.push_back(msg);

        if (_logs.size() > _maxHistory) {
            _logs.pop_front();
        }

        _version.fetch_add(1, std::memory_order_release);
    }

    void MemorySink::Clear() {
        std::scoped_lock lock(_mtx);

        _logs.clear();
        _version.fetch_add(1, std::memory_order_release);
    }

    uint64_t MemorySink::GetVersion() const {
        return _version.load(std::memory_order_acquire);
    }

    void MemorySink::CopyLogs(std::vector<LogMessage>& outLogs) const {
        std::scoped_lock lock(_mtx);
        outLogs.assign(_logs.begin(), _logs.end());
    }
}
