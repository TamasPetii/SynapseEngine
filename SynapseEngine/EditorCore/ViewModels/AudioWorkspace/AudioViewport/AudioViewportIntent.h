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
#include <variant>
#include <cstdint>

namespace Syn {
    struct AudioViewportPlayIntent {};
    struct AudioViewportPauseIntent {};
    struct AudioViewportTogglePlayIntent {};
    struct AudioViewportStopIntent {};
    struct AudioViewportSeekIntent { float timeInSeconds; };
    struct AudioViewportSkipIntent { float deltaSeconds; };
    struct AudioViewportSetVolumeIntent { float volume; };
    struct AudioViewportToggleMuteIntent {};
    struct AudioViewportSetSpeedIntent { float speed; };
    struct AudioViewportToggleLoopIntent {};

    using AudioViewportIntent = std::variant<
        AudioViewportPlayIntent,
        AudioViewportPauseIntent,
        AudioViewportTogglePlayIntent,
        AudioViewportStopIntent,
        AudioViewportSeekIntent,
        AudioViewportSkipIntent,
        AudioViewportSetVolumeIntent,
        AudioViewportToggleMuteIntent,
        AudioViewportSetSpeedIntent,
        AudioViewportToggleLoopIntent
    >;
}