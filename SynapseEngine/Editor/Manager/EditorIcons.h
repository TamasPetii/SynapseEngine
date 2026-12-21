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
#include <IconsFontAwesome5.h>

constexpr const char* FONT_DIR  = "Assets/Editor/Fonts";
constexpr const char* FONT_PATH = "Assets/Editor/Fonts/Font Awesome 5 Free-Solid-900.otf";
constexpr const char* ICON_PATH = "Assets/Editor/Icons";
constexpr const char* ASSET_PATH = "Assets";

// FileSystem icons
#define SYN_ICON_FOLDER         ICON_FA_FOLDER
#define SYN_ICON_FOLDER_OPEN    ICON_FA_FOLDER_OPEN
#define SYN_ICON_FOLDER_PLUS    ICON_FA_FOLDER_PLUS
#define SYN_ICON_FILE           ICON_FA_FILE
#define SYN_ICON_FILE_ALT       ICON_FA_FILE_ALT
#define SYN_ICON_FILE_CODE      ICON_FA_FILE_CODE
#define SYN_ICON_FILE_IMAGE     ICON_FA_FILE_IMAGE
#define SYN_ICON_FILE_AUDIO     ICON_FA_FILE_AUDIO
#define SYN_ICON_FILE_VIDEO     ICON_FA_FILE_VIDEO
#define SYN_ICON_FONT           ICON_FA_FONT
#define SYN_ICON_IMAGE          ICON_FA_IMAGE
#define SYN_ICON_CODE           ICON_FA_CODE
#define SYN_ICON_CLOCK          ICON_FA_CLOCK

// Content browser icons
#define SYN_ICON_ARROW_UP       ICON_FA_ARROW_UP
#define SYN_ICON_ARROW_LEFT     ICON_FA_ARROW_LEFT
#define SYN_ICON_ARROW_RIGHT    ICON_FA_ARROW_RIGHT
#define SYN_ICON_HOME           ICON_FA_HOME
#define SYN_ICON_ELLIPSIS_H     ICON_FA_ELLIPSIS_H
#define SYN_ICON_COLUMNS        ICON_FA_COLUMNS
#define SYN_ICON_CHEVRON_RIGHT  ICON_FA_CHEVRON_RIGHT
#define SYN_ICON_CHEVRON_DOWN   ICON_FA_CHEVRON_DOWN
#define SYN_ICON_CHEVRON_UP     ICON_FA_CHEVRON_UP
#define SYN_ICON_SEARCH         ICON_FA_SEARCH

// Hierarchy icons
#define SYN_ICON_LIST           ICON_FA_LIST
#define SYN_ICON_PLUS           ICON_FA_PLUS
#define SYN_ICON_EYE            ICON_FA_EYE
#define SYN_ICON_EYE_SLASH      ICON_FA_EYE_SLASH
#define SYN_ICON_LOCK           ICON_FA_LOCK
#define SYN_ICON_LOCK_OPEN      ICON_FA_LOCK_OPEN
#define SYN_ICON_CUBE           ICON_FA_CUBE
#define SYN_ICON_CUBES          ICON_FA_CUBES
#define SYN_ICON_VIDEO          ICON_FA_VIDEO
#define SYN_ICON_TRASH          ICON_FA_TRASH
#define SYN_ICON_COPY           ICON_FA_COPY
#define SYN_ICON_EXPAND_ALL     ICON_FA_ANGLE_DOUBLE_DOWN
#define SYN_ICON_COLLAPSE_ALL   ICON_FA_ANGLE_DOUBLE_UP

// Profiler
#define SYN_ICON_CHART_BAR      ICON_FA_CHART_BAR
#define SYN_ICON_CHART_LINE     ICON_FA_CHART_LINE
#define SYN_ICON_MICROCHIP      ICON_FA_MICROCHIP
#define SYN_ICON_DESKTOP        ICON_FA_DESKTOP
#define SYN_ICON_MEMORY         ICON_FA_MEMORY
#define SYN_ICON_DATABASE       ICON_FA_DATABASE
#define SYN_ICON_TACHOMETER     ICON_FA_TACHOMETER_ALT
#define SYN_ICON_CUT            ICON_FA_CUT
#define SYN_ICON_COG            ICON_FA_COG
#define SYN_ICON_SORT_DOWN      ICON_FA_SORT_AMOUNT_DOWN
#define SYN_ICON_TIMES          ICON_FA_TIMES
#define SYN_ICON_CHECK          ICON_FA_CHECK

// Generic / Editor
#define SYN_ICON_AUDIO          ICON_FA_VOLUME_UP
#define SYN_ICON_VOLUME_UP      ICON_FA_VOLUME_UP
#define SYN_ICON_VOLUME_DOWN    ICON_FA_VOLUME_DOWN
#define SYN_ICON_VOLUME_MUTE    ICON_FA_VOLUME_MUTE
#define SYN_ICON_VOLUME_OFF     ICON_FA_VOLUME_OFF
#define SYN_ICON_WAVEFORM       ICON_FA_WAVE_SQUARE
#define SYN_ICON_MUSIC          ICON_FA_MUSIC
#define SYN_ICON_LOOP           ICON_FA_RETWEET
#define SYN_ICON_GAMEPAD        ICON_FA_GAMEPAD
#define SYN_ICON_ARROWS_ALT     ICON_FA_ARROWS_ALT
#define SYN_ICON_LAYER_GROUP    ICON_FA_LAYER_GROUP
#define SYN_ICON_BUG            ICON_FA_BUG

#define SYN_ICON_PLAY           ICON_FA_PLAY
#define SYN_ICON_PAUSE          ICON_FA_PAUSE
#define SYN_ICON_STOP           ICON_FA_STOP
#define SYN_ICON_STEP_BACKWARD  ICON_FA_STEP_BACKWARD
#define SYN_ICON_STEP_FORWARD   ICON_FA_STEP_FORWARD
#define SYN_ICON_FAST_BACKWARD  ICON_FA_FAST_BACKWARD
#define SYN_ICON_FAST_FORWARD   ICON_FA_FAST_FORWARD
#define SYN_ICON_FIT_VIEW       ICON_FA_EXPAND_ARROWS_ALT

#define SYN_ICON_SLIDERS_H      ICON_FA_SLIDERS_H
#define SYN_ICON_GLOBE          ICON_FA_GLOBE
#define SYN_ICON_CROP           ICON_FA_CROP
#define SYN_ICON_MAGIC          ICON_FA_MAGIC
#define SYN_ICON_LIGHTBULB      ICON_FA_LIGHTBULB
#define SYN_ICON_SUN            ICON_FA_SUN     
#define SYN_ICON_RUNNING        ICON_FA_RUNNING 
#define SYN_ICON_SPOTLIGHT      ICON_FA_BULLHORN
#define SYN_ICON_FILTER         ICON_FA_FILTER
#define SYN_ICON_CAMERA         ICON_FA_CAMERA

#define SYN_ICON_INFO_CIRCLE          ICON_FA_INFO_CIRCLE
#define SYN_ICON_EXCLAMATION_TRIANGLE ICON_FA_EXCLAMATION_TRIANGLE
#define SYN_ICON_TIMES_CIRCLE         ICON_FA_TIMES_CIRCLE
#define SYN_ICON_ARROW_DOWN           ICON_FA_ARROW_DOWN
#define SYN_ICON_TAG            ICON_FA_TAG
#define SYN_ICON_TERMINAL       ICON_FA_TERMINAL
#define SYN_ICON_LEVEL_DOWN_ALT ICON_FA_LEVEL_DOWN_ALT
#define SYN_ICON_DRAW_POLYGON   ICON_FA_DRAW_POLYGON
#define SYN_ICON_SYNC           ICON_FA_SYNC
#define SYN_ICON_PROJECT_DIAGRAM ICON_FA_PROJECT_DIAGRAM
#define SYN_ICON_FILM           ICON_FA_FILM
#define SYN_ICON_BONE           ICON_FA_BONE
#define SYN_ICON_KEY            ICON_FA_KEY
#define SYN_ICON_BRUSH			ICON_FA_BRUSH
// Workspace Labels
#define SYN_WS_SCENE            SYN_ICON_GLOBE " Scene"
#define SYN_WS_MODEL            SYN_ICON_DRAW_POLYGON " Model"
#define SYN_WS_MATERIAL         SYN_ICON_MAGIC " Material"
#define SYN_WS_TEXTURE          SYN_ICON_IMAGE " Texture"
#define SYN_WS_ANIMATION        SYN_ICON_RUNNING " Animation"
#define SYN_WS_AUDIO            SYN_ICON_AUDIO " Audio"
#define SYN_WS_VIDEO            SYN_ICON_VIDEO " Video"

#define SYN_ICON_MODEL               ICON_FA_SHAPES
#define SYN_ICON_ANIMATION           ICON_FA_RUNNING
#define SYN_ICON_BOX_COLLIDER        ICON_FA_BOX
#define SYN_ICON_CAPSULE_COLLIDER    ICON_FA_CAPSULES
#define SYN_ICON_CONVEX_COLLIDER     ICON_FA_GEM
#define SYN_ICON_SPHERE_COLLIDER     ICON_FA_CIRCLE
#define SYN_ICON_MESH_COLLIDER       ICON_FA_DRAW_POLYGON
#define SYN_ICON_RIGID_BODY          ICON_FA_WEIGHT_HANGING

#define SYN_ICON_TH             ICON_FA_TH
#define SYN_ICON_TH_LARGE       ICON_FA_TH_LARGE
#define SYN_ICON_BORDER_ALL     ICON_FA_BORDER_ALL