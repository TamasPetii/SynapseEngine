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
#include "Editor/Widgets/UiWidgets.h"
#include <format>
#include <string_view>

namespace Syn
{
    void MainMenuView::Draw(MainMenuViewModel& vm) {
        const MainMenuState& state = vm.GetState();

        UI::SubMenu({
            .label = keys.main_menu.file,
        }, [&] {
            UI::MenuItem({
                .label    = keys.main_menu.new_scene,
                .shortcut = "Ctrl+N",
                .onClick  = [&] { vm.Dispatch(NewSceneIntent{}); },
            });

            UI::MenuItem({
                .label    = keys.main_menu.load_scene,
                .shortcut = "Ctrl+O",
                .onClick  = [&] { vm.Dispatch(LoadSceneIntent{}); },
            });

            UI::MenuItem({
                .label    = keys.main_menu.save_scene,
                .shortcut = "Ctrl+S",
                .onClick  = [&] { vm.Dispatch(SaveSceneIntent{}); },
            });
        });

        UI::SubMenu({
            .label = keys.main_menu.edit,
        }, [&] {
            UI::MenuItem({
                .label    = keys.main_menu.undo,
                .shortcut = "Ctrl+Z",
                .enabled  = state.canUndo,
                .onClick  = [&] { vm.Dispatch(UndoIntent{}); },
            });

            UI::MenuItem({
                .label    = keys.main_menu.redo,
                .shortcut = "Ctrl+Y",
                .enabled  = state.canRedo,
                .onClick  = [&] { vm.Dispatch(RedoIntent{}); },
            });
        });

        UI::SubMenu({
            .label = keys.main_menu.view,
        }, [&] {});

        UI::SubMenu({
            .label = keys.main_menu.tools,
        }, [&] {});

        UI::SubMenu({
            .label = keys.main_menu.settings,
        }, [&] {
            UI::SubMenu({
                .label = keys.main_menu.language,
                .icon  = UI::Icon::Globe,
            }, [&] {
                auto& langMgr = LanguageManager::Instance();
                const std::string_view activeCode = langMgr.ActiveLanguage();

                for (const auto& lang : langMgr.AvailableLanguages()) {
                    const bool isActive = (activeCode == lang.code);
                    UI::MenuItem({
                        .label    = UI::Raw(std::format("{} ({})", lang.name, lang.code)),
                        .selected = isActive,
                        .onClick  = [&langMgr, code = lang.code] { langMgr.SetActiveLanguage(code); },
                    });
                }
            });
        });

        UI::SubMenu({
            .label = keys.main_menu.help,
        }, [&] {
            UI::MenuItem({
                .label   = keys.main_menu.documentation,
                .enabled = false,
            });

            UI::MenuItem({
                .label   = keys.main_menu.about,
                .enabled = false,
            });
        });
    }
}
