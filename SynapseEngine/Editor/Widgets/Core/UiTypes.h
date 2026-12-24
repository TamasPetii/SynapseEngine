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
#include "Editor/Manager/EditorIcons.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include <cstdint>
#include <imgui.h>

namespace Syn::UI
{
    enum class TextTone : uint8_t {
        Primary,
        Secondary,
        Muted,
        Accent,
        Success,
        Warning,
        Error,
        Critical
    };

    enum class ExpandCommand : uint8_t {
        None,
        ExpandAll,
        CollapseAll
    };

    enum class SplitAxis : uint8_t {
        Horizontal,
        Vertical
    };

    struct WidgetResult {
        bool changed = false;
        bool activated = false;
        bool deactivated = false;
        bool hovered = false;
        bool clicked = false;
        bool doubleClicked = false;

        explicit operator bool() const noexcept { return changed || clicked; }
    };

    struct Icon {
        static constexpr const char* None               = "";

        // FileSystem
        static constexpr const char* Folder             = SYN_ICON_FOLDER;
        static constexpr const char* FolderOpen         = SYN_ICON_FOLDER_OPEN;
        static constexpr const char* FolderPlus         = SYN_ICON_FOLDER_PLUS;
        static constexpr const char* File               = SYN_ICON_FILE;
        static constexpr const char* FileAlt            = SYN_ICON_FILE_ALT;
        static constexpr const char* FileCode           = SYN_ICON_FILE_CODE;
        static constexpr const char* FileImage          = SYN_ICON_FILE_IMAGE;
        static constexpr const char* FileAudio          = SYN_ICON_FILE_AUDIO;
        static constexpr const char* FileVideo          = SYN_ICON_FILE_VIDEO;
        static constexpr const char* Font               = SYN_ICON_FONT;
        static constexpr const char* Image              = SYN_ICON_IMAGE;
        static constexpr const char* Code               = SYN_ICON_CODE;
        static constexpr const char* Clock              = SYN_ICON_CLOCK;

        // Navigation & Content Browser
        static constexpr const char* ArrowUp            = SYN_ICON_ARROW_UP;
        static constexpr const char* ArrowDown          = SYN_ICON_ARROW_DOWN;
        static constexpr const char* ArrowLeft          = SYN_ICON_ARROW_LEFT;
        static constexpr const char* ArrowRight         = SYN_ICON_ARROW_RIGHT;
        static constexpr const char* Home               = SYN_ICON_HOME;
        static constexpr const char* EllipsisH          = SYN_ICON_ELLIPSIS_H;
        static constexpr const char* Columns            = SYN_ICON_COLUMNS;
        static constexpr const char* ChevronRight       = SYN_ICON_CHEVRON_RIGHT;
        static constexpr const char* ChevronDown        = SYN_ICON_CHEVRON_DOWN;
        static constexpr const char* ChevronUp          = SYN_ICON_CHEVRON_UP;
        static constexpr const char* Search             = SYN_ICON_SEARCH;

        // Hierarchy & Actions
        static constexpr const char* List               = SYN_ICON_LIST;
        static constexpr const char* Grid               = SYN_ICON_TH;
        static constexpr const char* GridLarge          = SYN_ICON_TH_LARGE;
        static constexpr const char* BorderAll          = SYN_ICON_BORDER_ALL;
        static constexpr const char* Plus               = SYN_ICON_PLUS;
        static constexpr const char* Eye                = SYN_ICON_EYE;
        static constexpr const char* EyeSlash           = SYN_ICON_EYE_SLASH;
        static constexpr const char* Lock               = SYN_ICON_LOCK;
        static constexpr const char* LockOpen           = SYN_ICON_LOCK_OPEN;
        static constexpr const char* Cube               = SYN_ICON_CUBE;
        static constexpr const char* Cubes              = SYN_ICON_CUBES;
        static constexpr const char* Video              = SYN_ICON_VIDEO;
        static constexpr const char* Trash              = SYN_ICON_TRASH;
        static constexpr const char* Copy               = SYN_ICON_COPY;
        static constexpr const char* ExpandAll          = SYN_ICON_EXPAND_ALL;
        static constexpr const char* CollapseAll        = SYN_ICON_COLLAPSE_ALL;

        // Profiler & Diagnostics
        static constexpr const char* ChartBar           = SYN_ICON_CHART_BAR;
        static constexpr const char* ChartLine          = SYN_ICON_CHART_LINE;
        static constexpr const char* Microchip          = SYN_ICON_MICROCHIP;
        static constexpr const char* Desktop            = SYN_ICON_DESKTOP;
        static constexpr const char* Memory             = SYN_ICON_MEMORY;
        static constexpr const char* Database           = SYN_ICON_DATABASE;
        static constexpr const char* Tachometer         = SYN_ICON_TACHOMETER;
        static constexpr const char* Cut                = SYN_ICON_CUT;
        static constexpr const char* Cog                = SYN_ICON_COG;
        static constexpr const char* SortDown           = SYN_ICON_SORT_DOWN;
        static constexpr const char* Times              = SYN_ICON_TIMES;
        static constexpr const char* Check              = SYN_ICON_CHECK;

        // Media & Playback
        static constexpr const char* Audio              = SYN_ICON_AUDIO;
        static constexpr const char* VolumeUp           = SYN_ICON_VOLUME_UP;
        static constexpr const char* VolumeDown         = SYN_ICON_VOLUME_DOWN;
        static constexpr const char* VolumeMute         = SYN_ICON_VOLUME_MUTE;
        static constexpr const char* VolumeOff          = SYN_ICON_VOLUME_OFF;
        static constexpr const char* Waveform           = SYN_ICON_WAVEFORM;
        static constexpr const char* Music              = SYN_ICON_MUSIC;
        static constexpr const char* Loop               = SYN_ICON_LOOP;
        static constexpr const char* Play               = SYN_ICON_PLAY;
        static constexpr const char* Pause              = SYN_ICON_PAUSE;
        static constexpr const char* Stop               = SYN_ICON_STOP;
        static constexpr const char* StepBackward       = SYN_ICON_STEP_BACKWARD;
        static constexpr const char* StepForward        = SYN_ICON_STEP_FORWARD;
        static constexpr const char* FastBackward       = SYN_ICON_FAST_BACKWARD;
        static constexpr const char* FastForward        = SYN_ICON_FAST_FORWARD;
        static constexpr const char* FitView            = SYN_ICON_FIT_VIEW;

        // Scene & Components
        static constexpr const char* Gamepad            = SYN_ICON_GAMEPAD;
        static constexpr const char* ArrowsAlt          = SYN_ICON_ARROWS_ALT;
        static constexpr const char* LayerGroup         = SYN_ICON_LAYER_GROUP;
        static constexpr const char* Bug                = SYN_ICON_BUG;
        static constexpr const char* Sliders            = SYN_ICON_SLIDERS_H;
        static constexpr const char* Globe              = SYN_ICON_GLOBE;
        static constexpr const char* Crop               = SYN_ICON_CROP;
        static constexpr const char* Magic              = SYN_ICON_MAGIC;
        static constexpr const char* Lightbulb          = SYN_ICON_LIGHTBULB;
        static constexpr const char* Sun                = SYN_ICON_SUN;
        static constexpr const char* Running            = SYN_ICON_RUNNING;
        static constexpr const char* Spotlight          = SYN_ICON_SPOTLIGHT;
        static constexpr const char* Filter             = SYN_ICON_FILTER;
        static constexpr const char* Camera             = SYN_ICON_CAMERA;
        static constexpr const char* InfoCircle         = SYN_ICON_INFO_CIRCLE;
        static constexpr const char* WarningTriangle    = SYN_ICON_EXCLAMATION_TRIANGLE;
        static constexpr const char* TimesCircle        = SYN_ICON_TIMES_CIRCLE;
        static constexpr const char* Tag                = SYN_ICON_TAG;
        static constexpr const char* Terminal           = SYN_ICON_TERMINAL;
        static constexpr const char* LevelDown          = SYN_ICON_LEVEL_DOWN_ALT;
        static constexpr const char* DrawPolygon        = SYN_ICON_DRAW_POLYGON;
        static constexpr const char* Sync               = SYN_ICON_SYNC;
        static constexpr const char* ProjectDiagram     = SYN_ICON_PROJECT_DIAGRAM;
        static constexpr const char* Film               = SYN_ICON_FILM;
        static constexpr const char* Bone               = SYN_ICON_BONE;
        static constexpr const char* Key                = SYN_ICON_KEY;
        static constexpr const char* Brush              = SYN_ICON_BRUSH;
        static constexpr const char* Model              = SYN_ICON_MODEL;
        static constexpr const char* Animation          = SYN_ICON_ANIMATION;
        static constexpr const char* BoxCollider        = SYN_ICON_BOX_COLLIDER;
        static constexpr const char* CapsuleCollider    = SYN_ICON_CAPSULE_COLLIDER;
        static constexpr const char* ConvexCollider     = SYN_ICON_CONVEX_COLLIDER;
        static constexpr const char* SphereCollider     = SYN_ICON_SPHERE_COLLIDER;
        static constexpr const char* MeshCollider       = SYN_ICON_MESH_COLLIDER;
        static constexpr const char* RigidBody          = SYN_ICON_RIGID_BODY;
    };

    inline ImVec4 ResolveToneColor(TextTone tone) {
        const auto& p = GetTheme().palette;
        switch (tone) {
            case TextTone::Primary:   return p.textPrimary;
            case TextTone::Secondary: return p.textSecondary;
            case TextTone::Muted:     return p.textMuted;
            case TextTone::Accent:    return p.accentText;
            case TextTone::Success:   return p.success;
            case TextTone::Warning:   return p.warning;
            case TextTone::Error:     return p.error;
            case TextTone::Critical:  return p.critical;
        }
        return p.textPrimary;
    }
}
