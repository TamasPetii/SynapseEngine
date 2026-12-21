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
#include "EditorCore/Api/IAnimationApi.h"
#include <variant>
#include <cstdint>
#include <string>

namespace Syn {
    struct SequencerScrubFrameIntent { int32_t frame; bool pausePlayback = true; };
    struct SequencerTogglePlayIntent {};
    struct SequencerStopIntent {};
    struct SequencerStepFrameIntent { int32_t delta; };
    struct SequencerSetSpeedIntent { float speed; };

    struct SequencerSelectTrackIntent {
        int32_t trackIndex;
        AnimationChannelType channel = AnimationChannelType::None;
    };

    struct SequencerSelectKeyframeIntent {
        AnimationKeyframeSelection selection;
    };

    struct SequencerToggleGroupIntent {
        uint32_t trackIndex;
        bool isExpanded;
    };

    struct SequencerExpandAllIntent {};
    struct SequencerCollapseAllIntent {};

    struct SequencerSetSearchIntent {
        std::string query;
    };

    struct SequencerMoveKeyframeIntent {
        int32_t trackIndex;
        AnimationChannelType channel;
        int32_t keyIndex;
        int32_t newFrame;
    };

    struct SequencerInsertKeyframeIntent {
        int32_t trackIndex;
        AnimationChannelType channel;
        int32_t frame;
    };

    struct SequencerDeleteKeyframeIntent {
        AnimationKeyframeSelection selection;
    };

    using AnimationSequencerIntent = std::variant<
        SequencerScrubFrameIntent,
        SequencerTogglePlayIntent,
        SequencerStopIntent,
        SequencerStepFrameIntent,
        SequencerSetSpeedIntent,
        SequencerSelectTrackIntent,
        SequencerSelectKeyframeIntent,
        SequencerToggleGroupIntent,
        SequencerExpandAllIntent,
        SequencerCollapseAllIntent,
        SequencerSetSearchIntent,
        SequencerMoveKeyframeIntent,
        SequencerInsertKeyframeIntent,
        SequencerDeleteKeyframeIntent
    >;
}
