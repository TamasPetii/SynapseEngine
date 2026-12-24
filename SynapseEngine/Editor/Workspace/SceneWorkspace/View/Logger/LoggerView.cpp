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

#include "LoggerView.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/UiWidgets.h"
#include "Engine/Logger/LogUtils.h"
#include <algorithm>
#include <array>
#include <format>
#include <span>
#include <string>
#include <vector>

namespace Syn
{
    void LoggerView::Draw(LoggerViewModel& vm) {
        const LoggerState& state = vm.GetState();

        UI::Window({
            .title   = keys.logger.window,
            .icon    = UI::Icon::Terminal,
            .padding = ImVec2(8.0f, 8.0f),
            .flags   = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse,
        }, [&] {
            DrawTopBar(vm, state);

            UI::Space();

            UI::Card({
                .title = keys.logger.logs_card,
                .icon  = UI::Icon::Terminal,
            }, [&] {
                const LoggerEntry* selectedEntry = state.settings.showDetailPane ? vm.FindSelectedEntry() : nullptr;
                const float availH = UI::RemainingHeight(12.0f, 80.0f);

                if (selectedEntry && availH > 160.0f) {
                    const float detailH = std::clamp(availH * 0.30f, 76.0f, 130.0f);
                    const float tableH = std::max(72.0f, availH - detailH - 6.0f);
                    DrawLogTable(vm, state, tableH);
                    UI::Space();
                    DrawDetailPane(vm, *selectedEntry, detailH);
                } else {
                    DrawLogTable(vm, state, availH);
                }
            });
        });
    }

    void LoggerView::DrawTopBar(LoggerViewModel& vm, const LoggerState& state) {
        const float barH = UI::FrameHeight();
        const float btnW = barH + 2.0f;

        auto drawLevelPill = [&](TextKey levelKey, LogLevel level, bool active, uint32_t count) {
            const std::string_view levelName = LanguageManager::Instance().Get(levelKey);
            UI::FilterPill({
                .id      = levelKey.id,
                .icon    = GetIconForLevel(level),
                .tooltip = UI::Raw(std::format("{} {} logs ({})", active ? "Hide" : "Show", levelName, count)),
                .tone    = GetToneForLevel(level),
                .count   = count,
                .active  = active,
                .onClick = [&] { vm.Dispatch(LoggerToggleLevelIntent{ level, !active }); },
            });
        };

        UI::Toolbar({
            .id          = keys.logger.window.id,
            .itemSpacing = 3.0f,
        }, [&](UI::ToolbarScope& t) {
            t.Left([&] {
                drawLevelPill(keys.logger.level_info, LogLevel::Info, state.filters.showInfo, state.counts.info);
                t.NextItem();

                drawLevelPill(keys.logger.level_warning, LogLevel::Warning, state.filters.showWarning, state.counts.warning);
                t.NextItem();

                drawLevelPill(keys.logger.level_error, LogLevel::Error, state.filters.showError, state.counts.error);
                t.NextItem();

                drawLevelPill(keys.logger.level_critical, LogLevel::Critical, state.filters.showCritical, state.counts.critical);

                UI::SameLine(8.0f);

                const float fallbackRightW = (btnW * 6.0f) + (3.0f * 5.0f) + 8.0f;
                const float searchW = t.AvailableLeftWidth(0.0f, fallbackRightW);
                if (searchW >= 64.0f) {
                    UI::SearchBar({
                        .id          = keys.logger.filter_placeholder.id,
                        .value       = state.filters.searchQuery,
                        .placeholder = keys.logger.filter_placeholder,
                        .width       = searchW,
                        .onChange    = [&](std::string query) { vm.Dispatch(LoggerSetSearchQueryIntent{ std::move(query) }); },
                    });
                }
            });

            t.Right([&] {
                UI::IconButton({
                    .id      = keys.logger.collapse_on.id,
                    .icon    = UI::Icon::LayerGroup,
                    .tooltip = state.settings.collapseDuplicates ? keys.logger.collapse_on : keys.logger.collapse_off,
                    .active  = state.settings.collapseDuplicates,
                    .width   = btnW,
                    .height  = barH,
                    .onClick = [&] { vm.Dispatch(LoggerSetCollapseDuplicatesIntent{ !state.settings.collapseDuplicates }); },
                });

                t.NextItem();

                UI::IconButton({
                    .id      = keys.logger.autoscroll_on.id,
                    .icon    = UI::Icon::ArrowDown,
                    .tooltip = state.settings.autoScroll ? keys.logger.autoscroll_on : keys.logger.autoscroll_off,
                    .active  = state.settings.autoScroll,
                    .width   = btnW,
                    .height  = barH,
                    .onClick = [&] { vm.Dispatch(LoggerSetAutoScrollIntent{ !state.settings.autoScroll }); },
                });

                t.NextItem();

                const bool isPaused = state.settings.pauseUpdates;
                UI::IconButton({
                    .id      = keys.logger.pause_tip.id,
                    .icon    = isPaused ? UI::Icon::Play : UI::Icon::Pause,
                    .tooltip = isPaused ? keys.logger.resume_tip : keys.logger.pause_tip,
                    .active  = isPaused,
                    .width   = btnW,
                    .height  = barH,
                    .onClick = [&] { vm.Dispatch(LoggerSetPauseIntent{ !isPaused }); },
                });

                t.NextItem();

                const bool showCopied = UI::GetContext().State().IsCopyFeedbackActive(keys.logger.copy_all_tip.id);
                UI::IconButton({
                    .id      = keys.logger.copy_all_tip.id,
                    .icon    = showCopied ? UI::Icon::Check : UI::Icon::Copy,
                    .tooltip = showCopied ? keys.logger.copied_tip : keys.logger.copy_all_tip,
                    .active  = showCopied,
                    .width   = btnW,
                    .height  = barH,
                    .onClick = [&] { UI::CopyToClipboard(vm.GenerateClipboardExport(), keys.logger.copy_all_tip.id); },
                });

                t.NextItem();

                UI::IconButton({
                    .id      = keys.logger.clear_tip.id,
                    .icon    = UI::Icon::Trash,
                    .tooltip = keys.logger.clear_tip,
                    .width   = btnW,
                    .height  = barH,
                    .onClick = [&] {
                        vm.Dispatch(LoggerClearIntent{});
                        _lastScrolledVersion = 0;
                    },
                });

                t.NextItem();

                UI::IconButton({
                    .id      = keys.logger.settings_tip.id,
                    .icon    = UI::Icon::Cog,
                    .tooltip = keys.logger.settings_tip,
                    .width   = btnW,
                    .height  = barH,
                    .onClick = [&] { UI::OpenPopup(keys.logger.settings_tip.id); },
                });
            });
        });

        DrawSettingsPopup(vm, state);
    }

    void LoggerView::DrawSettingsPopup(LoggerViewModel& vm, const LoggerState& state) {

        UI::Popup({
            .id      = keys.logger.settings_tip.id,
            .width   = 250.0f,
            .padding = ImVec2(10.0f, 8.0f),
        }, [&] {
            UI::Text({
                .text     = keys.logger.settings.title,
                .tone     = UI::TextTone::Primary,
                .semiBold = true,
            });
            UI::Divider();

            UI::Text({
                .text = keys.logger.settings.columns_section,
                .tone = UI::TextTone::Muted,
            });
            UI::Space();

            UI::Checkbox({
                .label    = keys.logger.settings.timestamp,
                .value    = state.settings.showTimestamp,
                .onChange = [&](bool v) { vm.Dispatch(LoggerSetShowTimestampIntent{ v }); },
            });

            UI::Checkbox({
                .label    = keys.logger.settings.level,
                .value    = state.settings.showLevel,
                .onChange = [&](bool v) { vm.Dispatch(LoggerSetShowLevelIntent{ v }); },
            });

            UI::Checkbox({
                .label    = keys.logger.settings.source,
                .value    = state.settings.showSource,
                .onChange = [&](bool v) { vm.Dispatch(LoggerSetShowSourceIntent{ v }); },
            });

            UI::Divider();

            UI::Text({
                .text = keys.logger.settings.behavior_section,
                .tone = UI::TextTone::Muted,
            });
            UI::Space();

            UI::Checkbox({
                .label    = keys.logger.settings.collapse_duplicates,
                .value    = state.settings.collapseDuplicates,
                .onChange = [&](bool v) { vm.Dispatch(LoggerSetCollapseDuplicatesIntent{ v }); },
            });

            UI::Checkbox({
                .label    = keys.logger.settings.auto_scroll,
                .value    = state.settings.autoScroll,
                .onChange = [&](bool v) { vm.Dispatch(LoggerSetAutoScrollIntent{ v }); },
            });

            UI::Checkbox({
                .label    = keys.logger.settings.show_details,
                .value    = state.settings.showDetailPane,
                .onChange = [&](bool v) { vm.Dispatch(LoggerSetShowDetailPaneIntent{ v }); },
            });

            UI::Checkbox({
                .label    = keys.logger.settings.pause_incoming,
                .value    = state.settings.pauseUpdates,
                .onChange = [&](bool v) { vm.Dispatch(LoggerSetPauseIntent{ v }); },
            });

            UI::Checkbox({
                .label    = keys.logger.settings.case_sensitive,
                .value    = state.filters.caseSensitive,
                .onChange = [&](bool v) { vm.Dispatch(LoggerSetCaseSensitiveIntent{ v }); },
            });
        });
    }

    void LoggerView::DrawLogTable(LoggerViewModel& vm, const LoggerState& state, float tableHeight) {
        const bool showTime = state.settings.showTimestamp;
        const bool showLevel = state.settings.showLevel;
        const bool showSource = state.settings.showSource;

        std::vector<UI::TableColumnDef> columns;
        columns.reserve(4);
        int colId = 0;

        if (showTime) {
            columns.push_back({
                .id       = colId++,
                .label    = keys.logger.col_time,
                .width    = 108.0f,
                .sortable = false,
            });
        }
        if (showLevel) {
            columns.push_back({
                .id       = colId++,
                .label    = keys.logger.col_level,
                .width    = 68.0f,
                .sortable = false,
            });
        }
        if (showSource) {
            columns.push_back({
                .id       = colId++,
                .label    = keys.logger.col_source,
                .width    = 175.0f,
                .sortable = false,
            });
        }
        columns.push_back({
            .id       = colId++,
            .label    = keys.logger.col_message,
            .width    = 1.0f,
            .stretch  = true,
            .sortable = false,
        });

        const bool hasFilters = !state.filters.searchQuery.empty()
            || !state.filters.showInfo
            || !state.filters.showWarning
            || !state.filters.showError
            || !state.filters.showCritical;

        const std::string tableId = std::format("logger.table_{}{}{}",
            showTime ? 1 : 0, showLevel ? 1 : 0, showSource ? 1 : 0);

        const bool shouldScroll = !state.filteredLogs.empty()
            && state.settings.autoScroll
            && state.version != _lastScrolledVersion;

        if (shouldScroll) _lastScrolledVersion = state.version;

        UI::DataTable({
            .id             = tableId,
            .columns        = columns,
            .emptyText      = (state.counts.total == 0) ? keys.logger.empty_none : keys.logger.empty_filtered,
            .emptyAction    = [&] {
                if (!hasFilters || state.counts.total == 0) return;

                UI::Button({
                    .label   = keys.logger.reset_filters,
                    .onClick = [&] {
                        vm.Dispatch(LoggerSetSearchQueryIntent{ "" });
                        vm.Dispatch(LoggerToggleLevelIntent{ LogLevel::Info, true });
                        vm.Dispatch(LoggerToggleLevelIntent{ LogLevel::Warning, true });
                        vm.Dispatch(LoggerToggleLevelIntent{ LogLevel::Error, true });
                        vm.Dispatch(LoggerToggleLevelIntent{ LogLevel::Critical, true });
                    },
                });
            },
            .isEmpty        = state.filteredLogs.empty(),
            .sortable       = false,
            .resizable      = true,
            .autoResizeY    = false,
            .freezeHeader   = true,
            .scrollToBottom = shouldScroll,
            .size           = ImVec2(0.0f, tableHeight),
        }, [&](UI::DataTableScope& t) {
            const auto& logs = state.filteredLogs;

            t.ClippedRows(static_cast<int>(logs.size()), [&](int row) {
                const LoggerEntry& entry = logs[static_cast<size_t>(row)];
                const bool isSelected = (state.selectedEntryId == entry.id);
                const UI::TextTone levelTone = GetToneForLevel(entry.level);

                std::array<UI::TableCell, 4> cells{};
                size_t cellCount = 0;

                if (showTime) {
                    cells[cellCount++] = {
                        .text = entry.timeShort,
                        .mono = true,
                        .tone = UI::TextTone::Muted,
                    };
                }

                if (showLevel) {
                    cells[cellCount++] = {
                        .text = GetShortLevelTag(entry.level),
                        .mono = true,
                        .tone = (entry.level == LogLevel::Info) ? UI::TextTone::Secondary : levelTone,
                    };
                }

                if (showSource) {
                    cells[cellCount++] = {
                        .text = entry.sourceShort,
                        .mono = true,
                        .tone = UI::TextTone::Muted,
                    };
                }

                cells[cellCount++] = {
                    .text  = entry.singleLineMessage,
                    .mono  = true,
                    .tone  = (entry.level == LogLevel::Info) ? UI::TextTone::Primary : levelTone,
                    .badge = (entry.duplicateCount > 1) ? std::format("x{}", entry.duplicateCount) : std::string{},
                };

                t.Row({
                    .selected      = isSelected,
                    .height        = 22.0f,
                    .rowTint       = GetRowTintForLevel(entry.level),
                    .cells         = std::span<const UI::TableCell>(cells.data(), cellCount),
                    .onClick       = [&] { vm.Dispatch(LoggerSelectEntryIntent{ isSelected ? 0 : entry.id }); },
                    .onRightClick  = [&] { vm.Dispatch(LoggerSelectEntryIntent{ entry.id }); },
                    .onHover       = [&] { DrawEntryTooltip(entry); },
                    .onContextMenu = [&] { DrawEntryContextMenu(vm, entry); },
                });
            });
        });
    }

    void LoggerView::DrawDetailPane(LoggerViewModel& vm, const LoggerEntry& entry, float detailHeight) {
        const UI::TextTone levelTone = GetToneForLevel(entry.level);
        constexpr float headerBtnSize = 22.0f;

        UI::InsetPanel({
            .id      = "logger.detail",
            .size    = ImVec2(0.0f, detailHeight),
            .padding = ImVec2(10.0f, 7.0f),
            .flags   = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse,
        }, [&] {
            UI::Toolbar({
                .id          = "logger.detail.header",
                .itemSpacing = 4.0f,
            }, [&](UI::ToolbarScope& t) {
                t.Left([&] {
                    UI::Text({
                        .text     = UI::Raw(std::format("{}  {}", GetIconForLevel(entry.level), GetShortLevelTag(entry.level))),
                        .tone     = levelTone,
                        .semiBold = true,
                    });

                    UI::SameLine(10.0f);

                    UI::Text({
                        .text = UI::Raw(entry.timeFull),
                        .tone = UI::TextTone::Muted,
                        .mono = true,
                    });

                    UI::SameLine(10.0f);

                    UI::Text({
                        .text = UI::Raw(entry.sourceShort),
                        .tone = UI::TextTone::Secondary,
                        .mono = true,
                    });

                    if (entry.duplicateCount > 1) {
                        UI::SameLine(8.0f);
                        UI::Text({
                            .text = UI::Raw(std::format("(x{})", entry.duplicateCount)),
                            .tone = UI::TextTone::Accent,
                            .mono = true,
                        });
                    }
                });

                t.Right([&] {
                    UI::IconButton({
                        .id      = keys.logger.copy_message_tip.id,
                        .icon    = UI::Icon::Copy,
                        .tooltip = keys.logger.copy_message_tip,
                        .width   = headerBtnSize,
                        .height  = headerBtnSize,
                        .onClick = [&] { UI::CopyToClipboard(entry.fullMessage); },
                    });

                    t.NextItem();

                    UI::IconButton({
                        .id      = keys.logger.close_details_tip.id,
                        .icon    = UI::Icon::Times,
                        .tooltip = keys.logger.close_details_tip,
                        .width   = headerBtnSize,
                        .height  = headerBtnSize,
                        .onClick = [&] { vm.Dispatch(LoggerSelectEntryIntent{ 0 }); },
                    });
                });
            });

            UI::Divider();

            UI::ScrollChild("logger.detail.body", ImVec2(0.0f, 0.0f), [&] {
                UI::Text({
                    .text = UI::Raw(entry.fullMessage),
                    .tone = UI::TextTone::Primary,
                    .mono = true,
                    .wrap = true,
                });
            });
        });
    }

    void LoggerView::DrawEntryTooltip(const LoggerEntry& entry) const {

        UI::InfoTooltip({
            .title     = UI::Raw(std::format("{}  {}", GetIconForLevel(entry.level), GetShortLevelTag(entry.level))),
            .titleTone = GetToneForLevel(entry.level),
            .minSize   = ImVec2(240.0f, 0.0f),
            .maxSize   = ImVec2(540.0f, 360.0f),
        }, [&](UI::TooltipScope& tt) {
            tt.Section([&](UI::TooltipTable& tbl) {
                tbl.Row({
                    .label = keys.logger.tooltip.time,
                    .value = UI::Raw(entry.timeFull),
                });

                tbl.Row({
                    .label     = keys.logger.tooltip.source,
                    .value     = UI::Raw(entry.sourceShort),
                    .highlight = true,
                });

                if (entry.duplicateCount > 1) {
                    tbl.Row({
                        .label     = keys.logger.tooltip.occurrences,
                        .value     = UI::Raw(std::to_string(entry.duplicateCount)),
                        .valueTone = UI::TextTone::Accent,
                    });
                }
            });

            tt.MonoBlock(UI::Raw(entry.fullMessage), 510.0f);
        });
    }

    void LoggerView::DrawEntryContextMenu(LoggerViewModel& vm, const LoggerEntry& entry) const {

        UI::MenuItem({
            .label   = keys.logger.menu.copy_message,
            .icon    = UI::Icon::Copy,
            .onClick = [&] { UI::CopyToClipboard(entry.fullMessage); },
        });

        UI::MenuItem({
            .label   = keys.logger.menu.copy_full,
            .icon    = UI::Icon::Copy,
            .onClick = [&] {
                const std::string full = std::format("[{}] [{}] [{}] {}",
                    entry.timeFull, LogUtils::LevelToString(entry.level), entry.sourceShort, entry.fullMessage);
                UI::CopyToClipboard(full);
            },
        });

        UI::MenuItem({
            .label   = keys.logger.menu.copy_source,
            .icon    = UI::Icon::Copy,
            .onClick = [&] { UI::CopyToClipboard(entry.sourceShort); },
        });

        UI::Divider();

        UI::MenuItem({
            .label   = keys.logger.menu.filter_source,
            .icon    = UI::Icon::Filter,
            .onClick = [&] {
                const size_t colon = entry.sourceShort.find(':');
                const std::string fileOnly = (colon == std::string::npos) ? entry.sourceShort : entry.sourceShort.substr(0, colon);
                vm.Dispatch(LoggerSetSearchQueryIntent{ fileOnly });
            },
        });

        UI::Divider();

        UI::MenuItem({
            .label   = keys.logger.menu.clear_all,
            .icon    = UI::Icon::Trash,
            .danger  = true,
            .onClick = [&] { vm.Dispatch(LoggerClearIntent{}); },
        });
    }

    UI::TextTone LoggerView::GetToneForLevel(LogLevel level) {
        switch (level) {
            case LogLevel::Info:     return UI::TextTone::Primary;
            case LogLevel::Warning:  return UI::TextTone::Warning;
            case LogLevel::Error:    return UI::TextTone::Error;
            case LogLevel::Critical: return UI::TextTone::Critical;
            default:                 return UI::TextTone::Primary;
        }
    }

    std::optional<ImVec4> LoggerView::GetRowTintForLevel(LogLevel level) {
        const auto& p = UI::GetTheme().palette;
        switch (level) {
            case LogLevel::Warning:  return UI::WithAlpha(p.warning, 0.05f);
            case LogLevel::Error:    return UI::WithAlpha(p.error, 0.08f);
            case LogLevel::Critical: return UI::WithAlpha(p.critical, 0.12f);
            default:                 return std::nullopt;
        }
    }

    const char* LoggerView::GetIconForLevel(LogLevel level) {
        switch (level) {
            case LogLevel::Info:     return UI::Icon::InfoCircle;
            case LogLevel::Warning:  return UI::Icon::WarningTriangle;
            case LogLevel::Error:    return UI::Icon::TimesCircle;
            case LogLevel::Critical: return UI::Icon::Bug;
            default:                 return UI::Icon::InfoCircle;
        }
    }

    const char* LoggerView::GetShortLevelTag(LogLevel level) {
        switch (level) {
            case LogLevel::Info:     return "INFO";
            case LogLevel::Warning:  return "WARN";
            case LogLevel::Error:    return "ERR";
            case LogLevel::Critical: return "CRIT";
            default:                 return "INFO";
        }
    }
}
