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

#include "MemoryView.h"
#include "Editor/Widgets/New/UiWidgets.h"
#include <array>
#include <format>
#include <span>

namespace Syn
{
    void MemoryView::Draw(MemoryViewModel& vm) {
        const MemoryState& state = vm.GetState();

        UI::Window({
            .title   = keys.memory.window,
            .icon    = UI::Icon::Memory,
            .padding = ImVec2(8.0f, 8.0f),
        }, [&] {
            UI::Card({
                .title = keys.memory.overview_card,
                .icon  = UI::Icon::ChartLine,
            }, [&] {
                DrawOverviewCard(vm, state);
            });

            UI::Card({
                .title = keys.memory.breakdown_card,
                .icon  = UI::Icon::Database,
            }, [&] {
                static const std::array<UI::SegmentedTabOption<MemoryTab>, 2> tabOptions{{
                    { MemoryTab::CPU, keys.memory.tab_cpu, UI::Icon::Microchip },
                    { MemoryTab::GPU, keys.memory.tab_gpu, UI::Icon::Desktop   },
                }};

                UI::SegmentedTabs<MemoryTab>({
                    .id       = keys.memory.breakdown_card.id,
                    .value    = state.activeTab,
                    .height   = 32.0f,
                    .options  = tabOptions,
                    .onChange = [&](MemoryTab tab) { vm.Dispatch(MemorySwitchTabIntent{ tab }); },
                });

                UI::Divider();

                const UI::ExpandCommand expandCmd = UI::TreeToolbar({
                    .id          = keys.memory.filter_allocations.id,
                    .searchValue = state.searchQuery,
                    .placeholder = keys.memory.filter_allocations,
                    .expandTip   = keys.memory.expand_groups,
                    .collapseTip = keys.memory.collapse_groups,
                    .onSearch    = [&](std::string query) { vm.Dispatch(MemorySetSearchQueryIntent{ std::move(query) }); },
                });

                const bool isCpu = (state.activeTab == MemoryTab::CPU);
                const auto& groups = isCpu ? state.cpuGroups : state.gpuGroups;

                uint64_t totalRefBytes = 0;
                for (const auto& g : groups) totalRefBytes += g.totalBytes;

                DrawMemoryTable(vm, groups, totalRefBytes, isCpu, expandCmd);
            });
        });
    }

    void MemoryView::DrawOverviewCard(MemoryViewModel& vm, const MemoryState& state) {
        const auto& s = state.summary;
        const bool isCpu = (state.activeTab == MemoryTab::CPU);

        UI::Toolbar({
            .id          = keys.memory.overview_card.id,
            .itemSpacing = 4.0f,
        }, [&](UI::ToolbarScope& t) {
            const float rowH = UI::FrameHeight();

            t.Left([&] {
                UI::IconButton({
                    .id      = keys.memory.pause_updates.id,
                    .icon    = state.isPaused ? UI::Icon::Play : UI::Icon::Pause,
                    .tooltip = state.isPaused ? keys.memory.resume_updates : keys.memory.pause_updates,
                    .active  = state.isPaused,
                    .width   = rowH + 2.0f,
                    .height  = rowH,
                    .onClick = [&] { vm.Dispatch(MemoryTogglePauseIntent{ !state.isPaused }); },
                });

                t.NextItem();

                UI::IconButton({
                    .id      = keys.memory.refresh_tip.id,
                    .icon    = UI::Icon::Sync,
                    .tooltip = keys.memory.refresh_tip,
                    .width   = rowH + 2.0f,
                    .height  = rowH,
                    .onClick = [&] { vm.Dispatch(MemoryRefreshNowIntent{}); },
                });
            });

            t.Right([&] {
                UI::TimedCopyButton({
                    .id      = keys.memory.copy_all_tip.id,
                    .tooltip = keys.memory.copy_all_tip,
                    .height  = rowH,
                    .onCopy  = [&] { return vm.GenerateCsvExport(true); },
                });

                t.NextItem();

                UI::IconButton({
                    .id      = keys.memory.settings_tip.id,
                    .icon    = UI::Icon::Cog,
                    .tooltip = keys.memory.settings_tip,
                    .width   = rowH + 2.0f,
                    .height  = rowH,
                    .onClick = [&] { UI::OpenPopup(keys.memory.settings_tip.id); },
                });
            });
        });

        DrawSettingsPopup(vm, state);

        UI::Space();

        std::string overlay;
        float budgetMB = 0.0f;
        std::span<const float> historySpan;

        if (isCpu) {
            historySpan = state.cpuRamHistoryMB;
            const uint64_t ramUsed = (s.processWorkingSetBytes > 0) ? s.processWorkingSetBytes : s.trackedCpuTotalBytes;
            budgetMB = static_cast<float>(static_cast<double>(s.systemTotalRamBytes) / (1024.0 * 1024.0));
            if (s.systemTotalRamBytes > 0) overlay = std::format("RAM: {}  |  Sys {}", UI::FormatBytes(ramUsed), UI::FormatBytes(s.systemTotalRamBytes));
            else overlay = std::format("RAM: {}", UI::FormatBytes(ramUsed));
        } else {
            historySpan = state.gpuVramHistoryMB;
            const uint64_t vramUsed = (s.vramUsageBytes > 0) ? s.vramUsageBytes : s.vmaAllocatedBytes;
            const uint64_t vramCap = (s.vramBudgetBytes > 0) ? s.vramBudgetBytes : s.vramTotalHeapBytes;
            budgetMB = static_cast<float>(static_cast<double>(vramCap) / (1024.0 * 1024.0));
            if (vramCap > 0) overlay = std::format("VRAM: {} / {} ({})", UI::FormatBytes(vramUsed), UI::FormatBytes(vramCap), UI::FormatPercent(vramUsed, vramCap));
            else overlay = std::format("VRAM: {}", UI::FormatBytes(vramUsed));
        }

        UI::MemoryGraph({
            .id        = keys.memory.overview_card.id,
            .historyMB = historySpan,
            .offset    = state.historyOffset,
            .count     = state.historyCount,
            .budgetMB  = budgetMB,
            .overlay   = UI::Raw(std::move(overlay)),
            .height    = 92.0f,
        });

        UI::Space();

        const uint64_t ramValBytes = (s.processWorkingSetBytes > 0) ? s.processWorkingSetBytes : s.trackedCpuTotalBytes;
        const uint64_t vramValBytes = (s.vramUsageBytes > 0) ? s.vramUsageBytes : s.vmaAllocatedBytes;

        const std::array<UI::MetricStripItem, 2> summaryItems{{
            {
                .icon    = UI::Icon::Microchip,
                .label   = keys.memory.ram_label,
                .value   = UI::Raw(UI::FormatBytes(ramValBytes)),
                .onHover = [&] { DrawCpuOverviewTooltip(s); },
            },
            {
                .icon    = UI::Icon::Desktop,
                .label   = keys.memory.vram_label,
                .value   = UI::Raw(UI::FormatBytes(vramValBytes)),
                .onHover = [&] { DrawGpuOverviewTooltip(s); },
            },
        }};

        UI::MetricStrip(keys.memory.overview_card.id, summaryItems);

        UI::Space();

        UI::PropertyGrid({
            .id = keys.memory.overview_card.id,
        }, [&](UI::PropertyScope& g) {
            if (!isCpu) {
                g.Section(keys.memory.gpu_allocations_section, [&] {
                    g.Indent([&] {
                        g.ReadOnly({
                            .label = keys.memory.vma_active_blocks,
                            .value = UI::Raw(std::format("{} / {}", UI::FormatBytes(s.vmaAllocatedBytes), UI::FormatBytes(s.vmaBlockBytes))),
                            .mono  = true,
                        });

                        g.ReadOnly({
                            .label = keys.memory.images_targets,
                            .value = UI::Raw(std::format("{} ({})", UI::FormatBytes(s.trackedGpuImageBytes), s.trackedGpuImageCount)),
                            .mono  = true,
                        });

                        g.ReadOnly({
                            .label = keys.memory.gpu_buffers,
                            .value = UI::Raw(std::format("{} ({})", UI::FormatBytes(s.trackedGpuBufferBytes), s.trackedGpuBufferCount)),
                            .mono  = true,
                        });
                    });
                });
            } else {
                g.Section(keys.memory.cpu_tracked_section, [&] {
                    g.Indent([&] {
                        g.ReadOnly({
                            .label = keys.memory.ecs_registry,
                            .value = UI::Raw(std::format("{} ({} pools)", UI::FormatBytes(s.trackedCpuEcsBytes), s.activeComponentPoolCount)),
                            .mono  = true,
                        });

                        g.ReadOnly({
                            .label = keys.memory.resource_managers,
                            .value = UI::Raw(UI::FormatBytes(s.trackedCpuManagerBytes)),
                            .mono  = true,
                        });

                        g.ReadOnly({
                            .label = keys.memory.scene_staging,
                            .value = UI::Raw(UI::FormatBytes(s.trackedCpuSceneBytes)),
                            .mono  = true,
                        });
                    });
                });
            }
        });
    }

    void MemoryView::DrawSettingsPopup(MemoryViewModel& vm, const MemoryState& state) {

        static const std::array<UI::SelectOption<float>, 5> refreshOptions{{
            { 0.25f, UI::Raw("0.25 s") },
            { 0.50f, UI::Raw("0.50 s") },
            { 1.00f, UI::Raw("1.00 s") },
            { 2.00f, UI::Raw("2.00 s") },
            { 5.00f, UI::Raw("5.00 s") },
        }};

        UI::Popup({
            .id    = keys.memory.settings_tip.id,
            .width = 240.0f,
        }, [&] {
            UI::SectionHeader(keys.memory.settings.refresh_rate);
            UI::Select<float>({
                .id       = keys.memory.settings.refresh_rate.id,
                .value    = state.refreshIntervalSec,
                .options  = refreshOptions,
                .width    = 240.0f,
                .onChange = [&](float v) { vm.Dispatch(MemorySetRefreshIntervalIntent{ v }); },
            });

            UI::Space();
            UI::SectionHeader(keys.memory.settings.display_filters);
            UI::Checkbox({
                .label    = keys.memory.settings.hide_zero,
                .value    = state.hideEmptyEntries,
                .onChange = [&](bool v) { vm.Dispatch(MemorySetHideEmptyIntent{ v }); },
            });

            UI::Space();
            UI::SectionHeader(keys.memory.settings.export_section);
            UI::Button({
                .label     = keys.memory.settings.copy_active_csv,
                .icon      = UI::Icon::Copy,
                .fullWidth = true,
                .height    = 28.0f,
                .onClick   = [&] { UI::CopyToClipboard(vm.GenerateCsvExport(false), keys.memory.copy_all_tip.id); },
            });
        });
    }

    void MemoryView::DrawMemoryTable(
        MemoryViewModel& vm,
        const std::vector<MemoryBreakdownGroup>& groups,
        uint64_t totalReferenceBytes,
        bool isCpuTab,
        UI::ExpandCommand expandCmd)
    {

        const std::array<UI::TableColumnDef, 3> columns{{
            {
                .id      = 0,
                .label   = keys.memory.col_resource,
                .width   = 1.0f,
                .stretch = true,
            },
            {
                .id          = 1,
                .label       = keys.memory.col_size,
                .width       = 96.0f,
                .defaultSort = true,
                .preferDesc  = true,
            },
            {
                .id         = 2,
                .label      = keys.memory.col_share,
                .width      = 72.0f,
                .preferDesc = true,
            },
        }};

        UI::TreeTable({
            .id           = isCpuTab ? "memory.cpu" : "memory.gpu",
            .columns      = columns,
            .emptyText    = keys.memory.empty_filtered,
            .isEmpty      = groups.empty(),
            .expandCmd    = expandCmd,
            .sortable     = true,
            .sortTristate = false,
            .resizable    = true,
            .autoResizeY  = true,
            .onSort       = [&](int colId, bool ascending, bool) {
                if (colId == 0) vm.Dispatch(MemorySetSortModeIntent{ ascending ? MemorySortMode::NameAsc : MemorySortMode::NameDesc });
                else vm.Dispatch(MemorySetSortModeIntent{ ascending ? MemorySortMode::SizeAsc : MemorySortMode::SizeDesc });
            },
        }, [&](UI::TreeTableScope& t) {
            t.ForEach(groups, [&](const MemoryBreakdownGroup& group) {
                const std::array<UI::TableCell, 2> groupCells{{
                    {
                        .text = UI::FormatBytes(group.totalBytes),
                        .mono = true,
                        .tone = UI::TextTone::Primary,
                    },
                    {
                        .text = UI::FormatPercent(group.totalBytes, totalReferenceBytes),
                        .mono = true,
                        .tone = UI::TextTone::Muted,
                    },
                }};

                t.Node({
                    .id          = group.name,
                    .label       = UI::Raw(group.name),
                    .bold        = true,
                    .defaultOpen = true,
                    .hasChildren = !group.subGroups.empty(),
                    .cells       = groupCells,
                    .onHover     = [&] {
                        const std::string sub = std::format("{} category groups", group.subGroups.size());
                        DrawAllocationTooltip(group.name, sub, group.totalBytes, group.auxBytes, group.itemCount, totalReferenceBytes, isCpuTab);
                    },
                }, [&] {
                    t.ForEach(group.subGroups, [&](const MemoryBreakdownSubGroup& sub) {
                        const std::array<UI::TableCell, 2> subCells{{
                            {
                                .text = UI::FormatBytes(sub.totalBytes),
                                .mono = true,
                                .tone = UI::TextTone::Secondary,
                            },
                            {
                                .text = UI::FormatPercent(sub.totalBytes, totalReferenceBytes),
                                .mono = true,
                                .tone = UI::TextTone::Muted,
                            },
                        }};

                        t.Node({
                            .id          = sub.name,
                            .label       = UI::Raw(sub.name),
                            .defaultOpen = false,
                            .hasChildren = !sub.entries.empty(),
                            .cells       = subCells,
                            .onHover     = [&] {
                                const std::string subtitle = std::format("{} entries in {}", sub.entries.size(), group.name);
                                DrawAllocationTooltip(sub.name, subtitle, sub.totalBytes, sub.auxBytes, sub.itemCount, totalReferenceBytes, isCpuTab);
                            },
                        }, [&] {
                            size_t entryIdx = 0;
                            t.ForEach(sub.entries, [&](const MemoryBreakdownEntry& entry) {
                                const std::string entryId = std::format("{}_{}", entry.name, entryIdx++);
                                const std::array<UI::TableCell, 2> entryCells{{
                                    {
                                        .text = UI::FormatBytes(entry.bytes),
                                        .mono = true,
                                        .tone = UI::TextTone::Secondary,
                                    },
                                    {
                                        .text = UI::FormatPercent(entry.bytes, totalReferenceBytes),
                                        .mono = true,
                                        .tone = UI::TextTone::Muted,
                                    },
                                }};

                                t.Leaf({
                                    .id      = entryId,
                                    .label   = UI::Raw(entry.name),
                                    .cells   = entryCells,
                                    .onHover = [&] {
                                        const std::string_view detail = entry.detail.empty() ? std::string_view(sub.name) : std::string_view(entry.detail);
                                        DrawAllocationTooltip(entry.name, detail, entry.bytes, entry.auxBytes, entry.count, totalReferenceBytes, isCpuTab);
                                    },
                                });
                            });
                        });
                    });
                });
            });
        });
    }

    void MemoryView::DrawCpuOverviewTooltip(const MemorySnapshotSummary& s) {

        UI::InfoTooltip({
            .title = keys.memory.tooltip.cpu_title,
        }, [&](UI::TooltipScope& tt) {
            tt.Section([&](UI::TooltipTable& tbl) {
                tbl.Row({
                    .label     = keys.memory.tooltip.working_set,
                    .value     = UI::Raw(UI::FormatBytes(s.processWorkingSetBytes)),
                    .highlight = true,
                });

                tbl.Row({
                    .label = keys.memory.tooltip.private_commit,
                    .value = UI::Raw(UI::FormatBytes(s.processPrivateBytes)),
                });

                tbl.Row({
                    .label = keys.memory.tooltip.peak_working_set,
                    .value = UI::Raw(UI::FormatBytes(s.processPeakWorkingSetBytes)),
                });

                if (s.systemTotalRamBytes > 0) {
                    const uint64_t sysUsed = (s.systemTotalRamBytes > s.systemAvailableRamBytes)
                        ? (s.systemTotalRamBytes - s.systemAvailableRamBytes) : 0;
                    tbl.Row({
                        .label = keys.memory.tooltip.system_ram,
                        .value = UI::Raw(std::format("{} / {}", UI::FormatBytes(sysUsed), UI::FormatBytes(s.systemTotalRamBytes))),
                    });
                }
            });

            tt.Section([&](UI::TooltipTable& tbl) {
                tbl.Row({
                    .label     = keys.memory.tooltip.tracked_engine_cpu,
                    .value     = UI::Raw(UI::FormatBytes(s.trackedCpuTotalBytes)),
                    .highlight = true,
                });

                tbl.Row({
                    .label  = keys.memory.tooltip.ecs_registry,
                    .value  = UI::Raw(std::format("{} ({} entities)", UI::FormatBytes(s.trackedCpuEcsBytes), s.activeEntityCount)),
                    .indent = 1,
                });

                tbl.Row({
                    .label  = keys.memory.tooltip.resource_managers,
                    .value  = UI::Raw(UI::FormatBytes(s.trackedCpuManagerBytes)),
                    .indent = 1,
                });

                tbl.Row({
                    .label  = keys.memory.tooltip.scene_staging,
                    .value  = UI::Raw(UI::FormatBytes(s.trackedCpuSceneBytes)),
                    .indent = 1,
                });
            });
        });
    }

    void MemoryView::DrawGpuOverviewTooltip(const MemorySnapshotSummary& s) {

        UI::InfoTooltip({
            .title    = keys.memory.tooltip.gpu_title,
            .subtitle = s.gpuDeviceName.empty() ? UI::UiText{} : UI::Raw(s.gpuDeviceName),
        }, [&](UI::TooltipScope& tt) {
            tt.Section([&](UI::TooltipTable& tbl) {
                tbl.Row({
                    .label     = keys.memory.tooltip.os_vram_usage,
                    .value     = UI::Raw(UI::FormatBytes(s.vramUsageBytes)),
                    .highlight = true,
                });

                if (s.vramBudgetBytes > 0) {
                    tbl.Row({
                        .label = keys.memory.tooltip.os_vram_budget,
                        .value = UI::Raw(std::format("{} ({})", UI::FormatBytes(s.vramBudgetBytes), UI::FormatPercent(s.vramUsageBytes, s.vramBudgetBytes))),
                    });
                }

                if (s.vramTotalHeapBytes > 0) {
                    tbl.Row({
                        .label = keys.memory.tooltip.physical_vram,
                        .value = UI::Raw(UI::FormatBytes(s.vramTotalHeapBytes)),
                    });
                }

                tbl.Row({
                    .label     = keys.memory.tooltip.vma_active,
                    .value     = UI::Raw(std::format("{} ({} allocs)", UI::FormatBytes(s.vmaAllocatedBytes), s.vmaAllocationCount)),
                    .highlight = true,
                });

                tbl.Row({
                    .label = keys.memory.tooltip.vma_blocks,
                    .value = UI::Raw(std::format("{} ({} blocks)", UI::FormatBytes(s.vmaBlockBytes), s.vmaBlockCount)),
                });

                if (s.vmaBlockBytes > s.vmaAllocatedBytes) {
                    const uint64_t unused = s.vmaBlockBytes - s.vmaAllocatedBytes;
                    tbl.Row({
                        .label = keys.memory.tooltip.vma_unused,
                        .value = UI::Raw(std::format("{} ({})", UI::FormatBytes(unused), UI::FormatPercent(unused, s.vmaBlockBytes))),
                    });
                }

                tbl.Row({
                    .label = keys.memory.tooltip.tracked_images,
                    .value = UI::Raw(std::format("{} ({})", UI::FormatBytes(s.trackedGpuImageBytes), s.trackedGpuImageCount)),
                });

                tbl.Row({
                    .label = keys.memory.tooltip.tracked_buffers,
                    .value = UI::Raw(std::format("{} ({})", UI::FormatBytes(s.trackedGpuBufferBytes), s.trackedGpuBufferCount)),
                });

                if (s.trackedGpuHostMappedBufferBytes > 0) {
                    tbl.Row({
                        .label  = keys.memory.tooltip.host_mapped_mirrors,
                        .value  = UI::Raw(UI::FormatBytes(s.trackedGpuHostMappedBufferBytes)),
                        .indent = 1,
                    });
                }
            });

            if (!s.gpuHeaps.empty()) {
                tt.Section([&](UI::TooltipTable& tbl) {
                    for (const auto& h : s.gpuHeaps) {
                        tbl.Row({
                            .label = UI::Raw(std::format("Heap {} ({})", h.heapIndex, h.isDeviceLocal ? "VRAM" : "Host")),
                            .value = UI::Raw(std::format("{} / {} (VMA {})",
                                UI::FormatBytes(h.usageBytes),
                                UI::FormatBytes(h.budgetBytes > 0 ? h.budgetBytes : h.heapSizeBytes),
                                UI::FormatBytes(h.vmaAllocatedBytes))),
                        });
                    }
                });
            }
        });
    }

    void MemoryView::DrawAllocationTooltip(
        std::string_view title,
        std::string_view subtitle,
        uint64_t bytes,
        uint64_t auxBytes,
        uint32_t count,
        uint64_t totalRefBytes,
        bool isCpuTab)
    {

        UI::InfoTooltip({
            .title    = UI::Raw(title),
            .subtitle = subtitle.empty() ? UI::UiText{} : UI::Raw(subtitle),
        }, [&](UI::TooltipScope& tt) {
            tt.Section([&](UI::TooltipTable& tbl) {
                tbl.Row({
                    .label     = keys.memory.tooltip.allocated,
                    .value     = UI::Raw(std::format("{} ({})", UI::FormatBytes(bytes), UI::FormatExactBytes(bytes))),
                    .highlight = true,
                });

                tbl.Row({
                    .label = keys.memory.tooltip.share_domain,
                    .value = UI::Raw(UI::FormatPercent(bytes, totalRefBytes)),
                });

                if (auxBytes > 0) {
                    if (isCpuTab) {
                        const uint64_t primaryBytes = (bytes > auxBytes) ? (bytes - auxBytes) : 0;
                        tbl.Row({
                            .label = keys.memory.tooltip.dense_primary,
                            .value = UI::Raw(std::format("{} ({})", UI::FormatBytes(primaryBytes), UI::FormatPercent(primaryBytes, bytes))),
                        });

                        tbl.Row({
                            .label = keys.memory.tooltip.sparse_aux,
                            .value = UI::Raw(std::format("{} ({})", UI::FormatBytes(auxBytes), UI::FormatPercent(auxBytes, bytes))),
                        });
                    } else {
                        const uint64_t deviceBytes = (bytes > auxBytes) ? (bytes - auxBytes) : 0;
                        tbl.Row({
                            .label = keys.memory.tooltip.device_local_gpu,
                            .value = UI::Raw(UI::FormatBytes(deviceBytes)),
                        });

                        tbl.Row({
                            .label = keys.memory.tooltip.host_mapped_mirror,
                            .value = UI::Raw(UI::FormatBytes(auxBytes)),
                        });
                    }
                }

                if (count > 0) {
                    tbl.Row({
                        .label = isCpuTab ? keys.memory.tooltip.items_entities : keys.memory.tooltip.allocations_copies,
                        .value = UI::Raw(std::to_string(count)),
                    });
                }
            });
        });
    }
}
