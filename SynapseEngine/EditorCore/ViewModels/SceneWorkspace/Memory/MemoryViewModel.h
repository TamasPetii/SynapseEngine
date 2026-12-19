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
#include "EditorCore/ViewModels/IViewModel.h"
#include "MemoryState.h"
#include "MemoryIntent.h"
#include <chrono>
#include <string>
#include <vector>

namespace Syn
{
    class MemoryViewModel : public IViewModel<MemoryState, MemoryIntent>
    {
    public:
        MemoryViewModel();
        ~MemoryViewModel() override = default;

        const MemoryState& GetState() const override;
        void SyncWithEngine() override;
        void Dispatch(const MemoryIntent& intent) override;

        std::string GenerateCsvExport(bool includeBothDomains = true) const;

    private:
        void RefreshSnapshotFromEngine();
        void RebuildProcessedViews();
        void ProcessGroups(
            const std::vector<MemoryBreakdownGroup>& source,
            std::vector<MemoryBreakdownGroup>& out
        ) const;

    private:
        MemoryState _state;
        MemorySnapshot _cachedSnapshot;
        std::chrono::steady_clock::time_point _lastRefreshTime;
        bool _forceRefresh = true;
    };
}
