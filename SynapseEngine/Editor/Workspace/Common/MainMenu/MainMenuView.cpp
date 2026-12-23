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

#include "MainMenuView.h"
#include "Editor/Widgets/Style/EditorTheme.h"

namespace Syn
{
    void MainMenuView::Draw(MainMenuViewModel& vm) {
        if (ImGui::BeginMenu("File")) {
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 5.0f));

            if (ImGui::MenuItem("New Scene", "Ctrl+N")) {
                vm.Dispatch(NewSceneIntent{});
            }

            if (ImGui::MenuItem("Load Scene...", "Ctrl+O")) {
                vm.Dispatch(LoadSceneIntent{});
            }

            if (ImGui::MenuItem("Save Scene", "Ctrl+S")) {
                vm.Dispatch(SaveSceneIntent{});
            }

            ImGui::PopStyleVar();
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Edit")) {
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 5.0f));

            ImGui::MenuItem("Undo", "Ctrl+Z", false, false);
            ImGui::MenuItem("Redo", "Ctrl+Y", false, false);
            ImGui::Separator();
            ImGui::MenuItem("Duplicate", "Ctrl+D", false, false);
            ImGui::MenuItem("Delete", "Del", false, false);

            ImGui::PopStyleVar();
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("View")) {
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 5.0f));

            ImGui::MenuItem("Scene Hierarchy", nullptr, true);
            ImGui::MenuItem("Inspector", nullptr, true);
            ImGui::MenuItem("Content Browser", nullptr, true);
            ImGui::MenuItem("Output Log", nullptr, true);
            ImGui::Separator();
            ImGui::MenuItem("Performance Profiler", nullptr, true);
            ImGui::MenuItem("Render Statistics", nullptr, true);
            ImGui::MenuItem("Graphics & Environment", nullptr, true);

            ImGui::PopStyleVar();
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Tools")) {
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 5.0f));

            ImGui::MenuItem("Shader Compiler", nullptr, false, false);
            ImGui::MenuItem("Asset Importer", nullptr, false, false);
            ImGui::MenuItem("GPU Capture", nullptr, false, false);

            ImGui::PopStyleVar();
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Settings")) {
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 5.0f));

            ImGui::MenuItem("Editor Preferences...", nullptr, false, false);
            ImGui::MenuItem("Project Settings...", nullptr, false, false);
            ImGui::MenuItem("Appearance & Theme...", nullptr, false, false);
            ImGui::MenuItem("Keyboard Shortcuts...", nullptr, false, false);

            ImGui::PopStyleVar();
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Help")) {
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 5.0f));

            ImGui::MenuItem("Documentation", nullptr, false, false);
            ImGui::MenuItem("About Synapse", nullptr, false, false);

            ImGui::PopStyleVar();
            ImGui::EndMenu();
        }
    }
}