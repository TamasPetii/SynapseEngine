// AUTO-GENERATED from Editor/Localization/Languages/en.json. Do not edit manually.
// Run `xmake locgen` to regenerate after updating en.json.

#pragma once
#include "Editor/Localization/TextKey.h"

namespace Syn
{
    struct LocalizationKeys {
        struct BenchmarkKeys {
            struct SettingsKeys {
                TextKey copy_active_csv { "benchmark.settings.copy_active_csv" };
                TextKey display_mode { "benchmark.settings.display_mode" };
                TextKey every_frame { "benchmark.settings.every_frame" };
                TextKey measured_frames { "benchmark.settings.measured_frames" };
                TextKey print_terminal { "benchmark.settings.print_terminal" };
                TextKey refresh_rate { "benchmark.settings.refresh_rate" };
                TextKey research_capture { "benchmark.settings.research_capture" };
                TextKey single_frame { "benchmark.settings.single_frame" };
                TextKey statistics { "benchmark.settings.statistics" };
                TextKey stats_window { "benchmark.settings.stats_window" };
                TextKey terminal_export { "benchmark.settings.terminal_export" };
                TextKey warmup_frames { "benchmark.settings.warmup_frames" };
            } settings{};

            struct TooltipKeys {
                TextKey captured_frames_fmt { "benchmark.tooltip.captured_frames_fmt" };
                TextKey last { "benchmark.tooltip.last" };
                TextKey max_val { "benchmark.tooltip.max_val" };
                TextKey mean { "benchmark.tooltip.mean" };
                TextKey min_val { "benchmark.tooltip.min_val" };
                TextKey p50 { "benchmark.tooltip.p50" };
                TextKey p80 { "benchmark.tooltip.p80" };
                TextKey p95 { "benchmark.tooltip.p95" };
                TextKey p99 { "benchmark.tooltip.p99" };
                TextKey pct_tot { "benchmark.tooltip.pct_tot" };
                TextKey samples_frames_fmt { "benchmark.tooltip.samples_frames_fmt" };
                TextKey stddev { "benchmark.tooltip.stddev" };
                TextKey window_frames_fmt { "benchmark.tooltip.window_frames_fmt" };
            } tooltip{};

            TextKey capture_fmt { "benchmark.capture_fmt" };
            TextKey capture_frozen_tip_fmt { "benchmark.capture_frozen_tip_fmt" };
            TextKey capture_run_tip_fmt { "benchmark.capture_run_tip_fmt" };
            TextKey captured_fmt { "benchmark.captured_fmt" };
            TextKey capturing_fmt { "benchmark.capturing_fmt" };
            TextKey col_cost_pct { "benchmark.col_cost_pct" };
            TextKey col_mean_ms { "benchmark.col_mean_ms" };
            TextKey col_pass { "benchmark.col_pass" };
            TextKey col_time_ms { "benchmark.col_time_ms" };
            TextKey collapse_groups { "benchmark.collapse_groups" };
            TextKey copy_all_tip { "benchmark.copy_all_tip" };
            TextKey cpu_label { "benchmark.cpu_label" };
            TextKey empty_filtered { "benchmark.empty_filtered" };
            TextKey expand_groups { "benchmark.expand_groups" };
            TextKey filter_phases_tip { "benchmark.filter_phases_tip" };
            TextKey filter_tasks { "benchmark.filter_tasks" };
            TextKey gpu_label { "benchmark.gpu_label" };
            TextKey group_summary { "benchmark.group_summary" };
            TextKey overview_card { "benchmark.overview_card" };
            TextKey pause_updates { "benchmark.pause_updates" };
            TextKey phase_finish { "benchmark.phase_finish" };
            TextKey phase_update { "benchmark.phase_update" };
            TextKey phase_upload_gpu { "benchmark.phase_upload_gpu" };
            TextKey reset_stats { "benchmark.reset_stats" };
            TextKey resume_updates { "benchmark.resume_updates" };
            TextKey settings_tip { "benchmark.settings_tip" };
            TextKey tab_cpu { "benchmark.tab_cpu" };
            TextKey tab_gpu { "benchmark.tab_gpu" };
            TextKey tasks_card { "benchmark.tasks_card" };
            TextKey total_cpu_title { "benchmark.total_cpu_title" };
            TextKey total_gpu_title { "benchmark.total_gpu_title" };
            TextKey warmup_fmt { "benchmark.warmup_fmt" };
            TextKey window { "benchmark.window" };
        } benchmark{};

        struct CommonKeys {
            TextKey browse { "common.browse" };
            TextKey cancel { "common.cancel" };
            TextKey clear { "common.clear" };
            TextKey collapse_all { "common.collapse_all" };
            TextKey copied { "common.copied" };
            TextKey copy { "common.copy" };
            TextKey delete_item { "common.delete_item" };
            TextKey empty { "common.empty" };
            TextKey expand_all { "common.expand_all" };
            TextKey grid_view { "common.grid_view" };
            TextKey hide_item { "common.hide_item" };
            TextKey list_view { "common.list_view" };
            TextKey lock_selection { "common.lock_selection" };
            TextKey loop { "common.loop" };
            TextKey mute { "common.mute" };
            TextKey no_results { "common.no_results" };
            TextKey none { "common.none" };
            TextKey ok { "common.ok" };
            TextKey pause { "common.pause" };
            TextKey play { "common.play" };
            TextKey refresh { "common.refresh" };
            TextKey rename { "common.rename" };
            TextKey reset { "common.reset" };
            TextKey reset_axis_fmt { "common.reset_axis_fmt" };
            TextKey search { "common.search" };
            TextKey search_placeholder { "common.search_placeholder" };
            TextKey settings { "common.settings" };
            TextKey show_item { "common.show_item" };
            TextKey speed { "common.speed" };
            TextKey step_backward { "common.step_backward" };
            TextKey step_forward { "common.step_forward" };
            TextKey stop { "common.stop" };
            TextKey unlock_selection { "common.unlock_selection" };
            TextKey unmute { "common.unmute" };
            TextKey volume { "common.volume" };
        } common{};

        struct ContentBrowserKeys {
            struct FilterKeys {
                TextKey title { "content_browser.filter.title" };
            } filter{};

            struct MenuKeys {
                TextKey copy_full_path { "content_browser.menu.copy_full_path" };
                TextKey copy_name { "content_browser.menu.copy_name" };
                TextKey copy_relative_path { "content_browser.menu.copy_relative_path" };
                TextKey new_folder { "content_browser.menu.new_folder" };
                TextKey open { "content_browser.menu.open" };
                TextKey open_folder { "content_browser.menu.open_folder" };
            } menu{};

            struct NewFolderKeys {
                TextKey create { "content_browser.new_folder.create" };
                TextKey placeholder { "content_browser.new_folder.placeholder" };
                TextKey title { "content_browser.new_folder.title" };
            } new_folder{};

            struct SettingsKeys {
                TextKey grid { "content_browser.settings.grid" };
                TextKey list { "content_browser.settings.list" };
                TextKey recursive_search { "content_browser.settings.recursive_search" };
                TextKey restrict_root { "content_browser.settings.restrict_root" };
                TextKey show_extensions { "content_browser.settings.show_extensions" };
                TextKey show_folders { "content_browser.settings.show_folders" };
                TextKey show_hidden { "content_browser.settings.show_hidden" };
                TextKey sort_by { "content_browser.settings.sort_by" };
                TextKey thumbnail_size { "content_browser.settings.thumbnail_size" };
                TextKey title { "content_browser.settings.title" };
                TextKey view_mode { "content_browser.settings.view_mode" };
            } settings{};

            struct SortKeys {
                TextKey name_asc { "content_browser.sort.name_asc" };
                TextKey name_desc { "content_browser.sort.name_desc" };
                TextKey size_asc { "content_browser.sort.size_asc" };
                TextKey size_desc { "content_browser.sort.size_desc" };
                TextKey type_asc { "content_browser.sort.type_asc" };
                TextKey type_desc { "content_browser.sort.type_desc" };
            } sort{};

            struct TooltipKeys {
                TextKey extension { "content_browser.tooltip.extension" };
                TextKey path { "content_browser.tooltip.path" };
                TextKey size { "content_browser.tooltip.size" };
                TextKey type { "content_browser.tooltip.type" };
            } tooltip{};

            TextKey back_tip { "content_browser.back_tip" };
            TextKey clear_filters { "content_browser.clear_filters" };
            TextKey col_name { "content_browser.col_name" };
            TextKey col_size { "content_browser.col_size" };
            TextKey col_type { "content_browser.col_type" };
            TextKey content_card { "content_browser.content_card" };
            TextKey empty_filtered { "content_browser.empty_filtered" };
            TextKey empty_folder { "content_browser.empty_folder" };
            TextKey empty_folders { "content_browser.empty_folders" };
            TextKey filter_active_fmt { "content_browser.filter_active_fmt" };
            TextKey filter_tip { "content_browser.filter_tip" };
            TextKey folders_card { "content_browser.folders_card" };
            TextKey forward_tip { "content_browser.forward_tip" };
            TextKey hide_folders_tip { "content_browser.hide_folders_tip" };
            TextKey home_tip { "content_browser.home_tip" };
            TextKey overflow_tip { "content_browser.overflow_tip" };
            TextKey refresh_tip { "content_browser.refresh_tip" };
            TextKey search_assets { "content_browser.search_assets" };
            TextKey search_recursive { "content_browser.search_recursive" };
            TextKey settings_tip { "content_browser.settings_tip" };
            TextKey show_folders_tip { "content_browser.show_folders_tip" };
            TextKey switch_grid_tip { "content_browser.switch_grid_tip" };
            TextKey switch_list_tip { "content_browser.switch_list_tip" };
            TextKey up_tip { "content_browser.up_tip" };
            TextKey window { "content_browser.window" };
        } content_browser{};

        struct HierarchyKeys {
            struct MenuKeys {
                TextKey animation { "hierarchy.menu.animation" };
                TextKey box_collider { "hierarchy.menu.box_collider" };
                TextKey camera { "hierarchy.menu.camera" };
                TextKey capsule { "hierarchy.menu.capsule" };
                TextKey capsule_collider { "hierarchy.menu.capsule_collider" };
                TextKey collider { "hierarchy.menu.collider" };
                TextKey cone { "hierarchy.menu.cone" };
                TextKey convex_collider { "hierarchy.menu.convex_collider" };
                TextKey copy { "hierarchy.menu.copy" };
                TextKey cube { "hierarchy.menu.cube" };
                TextKey cylinder { "hierarchy.menu.cylinder" };
                TextKey delete_entity { "hierarchy.menu.delete_entity" };
                TextKey delete_keep_children { "hierarchy.menu.delete_keep_children" };
                TextKey directional_light { "hierarchy.menu.directional_light" };
                TextKey empty_entity { "hierarchy.menu.empty_entity" };
                TextKey full_copy { "hierarchy.menu.full_copy" };
                TextKey grid { "hierarchy.menu.grid" };
                TextKey hemisphere { "hierarchy.menu.hemisphere" };
                TextKey lights { "hierarchy.menu.lights" };
                TextKey mesh_collider { "hierarchy.menu.mesh_collider" };
                TextKey model { "hierarchy.menu.model" };
                TextKey point_light { "hierarchy.menu.point_light" };
                TextKey pyramid { "hierarchy.menu.pyramid" };
                TextKey quad { "hierarchy.menu.quad" };
                TextKey shape { "hierarchy.menu.shape" };
                TextKey sphere { "hierarchy.menu.sphere" };
                TextKey sphere_collider { "hierarchy.menu.sphere_collider" };
                TextKey spot_light { "hierarchy.menu.spot_light" };
                TextKey torus { "hierarchy.menu.torus" };
            } menu{};

            TextKey add_entity { "hierarchy.add_entity" };
            TextKey empty { "hierarchy.empty" };
            TextKey entities_card { "hierarchy.entities_card" };
            TextKey move_entity { "hierarchy.move_entity" };
            TextKey window { "hierarchy.window" };
        } hierarchy{};

        struct InspectorKeys {
            struct AnimationKeys {
                TextKey card { "inspector.animation.card" };
                TextKey clip { "inspector.animation.clip" };
                TextKey speed { "inspector.animation.speed" };
            } animation{};

            struct AudioListenerKeys {
                TextKey active { "inspector.audio_listener.active" };
                TextKey card { "inspector.audio_listener.card" };
            } audio_listener{};

            struct AudioSourceKeys {
                TextKey card { "inspector.audio_source.card" };
                TextKey loop { "inspector.audio_source.loop" };
                TextKey max_distance { "inspector.audio_source.max_distance" };
                TextKey min_distance { "inspector.audio_source.min_distance" };
                TextKey pitch { "inspector.audio_source.pitch" };
                TextKey play { "inspector.audio_source.play" };
                TextKey sound_index { "inspector.audio_source.sound_index" };
                TextKey spatialized { "inspector.audio_source.spatialized" };
                TextKey volume { "inspector.audio_source.volume" };
            } audio_source{};

            struct BoxColliderKeys {
                TextKey card { "inspector.box_collider.card" };
                TextKey half_extents { "inspector.box_collider.half_extents" };
                TextKey local_offset { "inspector.box_collider.local_offset" };
            } box_collider{};

            struct CameraKeys {
                TextKey card { "inspector.camera.card" };
                TextKey distance { "inspector.camera.distance" };
                TextKey far_plane { "inspector.camera.far_plane" };
                TextKey fov { "inspector.camera.fov" };
                TextKey near_plane { "inspector.camera.near_plane" };
                TextKey orbit_camera { "inspector.camera.orbit_camera" };
                TextKey ortho_size { "inspector.camera.ortho_size" };
                TextKey orthographic { "inspector.camera.orthographic" };
                TextKey pitch { "inspector.camera.pitch" };
                TextKey sensitivity { "inspector.camera.sensitivity" };
                TextKey speed { "inspector.camera.speed" };
                TextKey yaw { "inspector.camera.yaw" };
            } camera{};

            struct CapsuleColliderKeys {
                TextKey card { "inspector.capsule_collider.card" };
                TextKey half_height { "inspector.capsule_collider.half_height" };
                TextKey local_offset { "inspector.capsule_collider.local_offset" };
                TextKey radius { "inspector.capsule_collider.radius" };
            } capsule_collider{};

            struct ConvexColliderKeys {
                TextKey card { "inspector.convex_collider.card" };
                TextKey local_offset { "inspector.convex_collider.local_offset" };
                TextKey target_lod { "inspector.convex_collider.target_lod" };
            } convex_collider{};

            struct DirectionLightKeys {
                TextKey card { "inspector.direction_light.card" };
                TextKey cascade_splits { "inspector.direction_light.cascade_splits" };
                TextKey cast_shadows { "inspector.direction_light.cast_shadows" };
                TextKey color { "inspector.direction_light.color" };
                TextKey shadow_distance { "inspector.direction_light.shadow_distance" };
                TextKey strength { "inspector.direction_light.strength" };
            } direction_light{};

            struct MaterialOverrideKeys {
                TextKey card { "inspector.material_override.card" };
                TextKey info { "inspector.material_override.info" };
                TextKey no_model_info { "inspector.material_override.no_model_info" };
                TextKey shared_entity { "inspector.material_override.shared_entity" };
                TextKey slot_fmt { "inspector.material_override.slot_fmt" };
            } material_override{};

            struct MeshColliderKeys {
                TextKey card { "inspector.mesh_collider.card" };
                TextKey local_offset { "inspector.mesh_collider.local_offset" };
                TextKey target_lod { "inspector.mesh_collider.target_lod" };
            } mesh_collider{};

            struct ModelKeys {
                TextKey asset { "inspector.model.asset" };
                TextKey card { "inspector.model.card" };
                TextKey cast_shadow { "inspector.model.cast_shadow" };
                TextKey none_asset { "inspector.model.none_asset" };
                TextKey receive_shadow { "inspector.model.receive_shadow" };
            } model{};

            struct PipelineOverrideKeys {
                TextKey card { "inspector.pipeline_override.card" };
                TextKey info { "inspector.pipeline_override.info" };
                TextKey no_model_info { "inspector.pipeline_override.no_model_info" };
                TextKey shared_entity { "inspector.pipeline_override.shared_entity" };
                TextKey slot_fmt { "inspector.pipeline_override.slot_fmt" };
            } pipeline_override{};

            struct PointLightKeys {
                TextKey card { "inspector.point_light.card" };
                TextKey cast_shadows { "inspector.point_light.cast_shadows" };
                TextKey color { "inspector.point_light.color" };
                TextKey far_plane { "inspector.point_light.far_plane" };
                TextKey near_plane { "inspector.point_light.near_plane" };
                TextKey radius { "inspector.point_light.radius" };
                TextKey strength { "inspector.point_light.strength" };
                TextKey weaken_dist { "inspector.point_light.weaken_dist" };
            } point_light{};

            struct RigidBodyKeys {
                TextKey card { "inspector.rigid_body.card" };
                TextKey friction { "inspector.rigid_body.friction" };
                TextKey layer { "inspector.rigid_body.layer" };
                TextKey mass { "inspector.rigid_body.mass" };
                TextKey motion_dynamic { "inspector.rigid_body.motion_dynamic" };
                TextKey motion_kinematic { "inspector.rigid_body.motion_kinematic" };
                TextKey motion_static { "inspector.rigid_body.motion_static" };
                TextKey motion_type { "inspector.rigid_body.motion_type" };
                TextKey restitution { "inspector.rigid_body.restitution" };
            } rigid_body{};

            struct SphereColliderKeys {
                TextKey card { "inspector.sphere_collider.card" };
                TextKey local_offset { "inspector.sphere_collider.local_offset" };
                TextKey radius { "inspector.sphere_collider.radius" };
            } sphere_collider{};

            struct SpotLightKeys {
                TextKey card { "inspector.spot_light.card" };
                TextKey cast_shadows { "inspector.spot_light.cast_shadows" };
                TextKey color { "inspector.spot_light.color" };
                TextKey far_plane { "inspector.spot_light.far_plane" };
                TextKey inner_angle { "inspector.spot_light.inner_angle" };
                TextKey near_plane { "inspector.spot_light.near_plane" };
                TextKey outer_angle { "inspector.spot_light.outer_angle" };
                TextKey range { "inspector.spot_light.range" };
                TextKey strength { "inspector.spot_light.strength" };
                TextKey weaken_dist { "inspector.spot_light.weaken_dist" };
            } spot_light{};

            struct TagKeys {
                TextKey card { "inspector.tag.card" };
                TextKey entity_id { "inspector.tag.entity_id" };
                TextKey is_active { "inspector.tag.is_active" };
                TextKey name { "inspector.tag.name" };
                TextKey name_placeholder { "inspector.tag.name_placeholder" };
                TextKey tag { "inspector.tag.tag" };
                TextKey tag_placeholder { "inspector.tag.tag_placeholder" };
            } tag{};

            struct TransformKeys {
                TextKey card { "inspector.transform.card" };
                TextKey position { "inspector.transform.position" };
                TextKey rotation { "inspector.transform.rotation" };
                TextKey scale { "inspector.transform.scale" };
            } transform{};

            TextKey add_component { "inspector.add_component" };
            TextKey add_mesh_renderer { "inspector.add_mesh_renderer" };
            TextKey add_point_light { "inspector.add_point_light" };
            TextKey available_components { "inspector.available_components" };
            TextKey no_selection { "inspector.no_selection" };
            TextKey window { "inspector.window" };
        } inspector{};

        struct LoggerKeys {
            struct MenuKeys {
                TextKey clear_all { "logger.menu.clear_all" };
                TextKey copy_full { "logger.menu.copy_full" };
                TextKey copy_message { "logger.menu.copy_message" };
                TextKey copy_source { "logger.menu.copy_source" };
                TextKey filter_source { "logger.menu.filter_source" };
            } menu{};

            struct SettingsKeys {
                TextKey auto_scroll { "logger.settings.auto_scroll" };
                TextKey behavior_section { "logger.settings.behavior_section" };
                TextKey case_sensitive { "logger.settings.case_sensitive" };
                TextKey collapse_duplicates { "logger.settings.collapse_duplicates" };
                TextKey columns_section { "logger.settings.columns_section" };
                TextKey level { "logger.settings.level" };
                TextKey pause_incoming { "logger.settings.pause_incoming" };
                TextKey show_details { "logger.settings.show_details" };
                TextKey source { "logger.settings.source" };
                TextKey timestamp { "logger.settings.timestamp" };
                TextKey title { "logger.settings.title" };
            } settings{};

            struct TooltipKeys {
                TextKey occurrences { "logger.tooltip.occurrences" };
                TextKey source { "logger.tooltip.source" };
                TextKey time { "logger.tooltip.time" };
            } tooltip{};

            TextKey autoscroll_off { "logger.autoscroll_off" };
            TextKey autoscroll_on { "logger.autoscroll_on" };
            TextKey clear_tip { "logger.clear_tip" };
            TextKey close_details_tip { "logger.close_details_tip" };
            TextKey col_level { "logger.col_level" };
            TextKey col_message { "logger.col_message" };
            TextKey col_source { "logger.col_source" };
            TextKey col_time { "logger.col_time" };
            TextKey collapse_off { "logger.collapse_off" };
            TextKey collapse_on { "logger.collapse_on" };
            TextKey copied_tip { "logger.copied_tip" };
            TextKey copy_all_tip { "logger.copy_all_tip" };
            TextKey copy_message_tip { "logger.copy_message_tip" };
            TextKey empty_filtered { "logger.empty_filtered" };
            TextKey empty_none { "logger.empty_none" };
            TextKey filter_placeholder { "logger.filter_placeholder" };
            TextKey level_critical { "logger.level_critical" };
            TextKey level_error { "logger.level_error" };
            TextKey level_info { "logger.level_info" };
            TextKey level_warning { "logger.level_warning" };
            TextKey logs_card { "logger.logs_card" };
            TextKey pause_tip { "logger.pause_tip" };
            TextKey reset_filters { "logger.reset_filters" };
            TextKey resume_tip { "logger.resume_tip" };
            TextKey settings_tip { "logger.settings_tip" };
            TextKey window { "logger.window" };
        } logger{};

        struct MemoryKeys {
            struct SettingsKeys {
                TextKey copy_active_csv { "memory.settings.copy_active_csv" };
                TextKey display_filters { "memory.settings.display_filters" };
                TextKey export_section { "memory.settings.export_section" };
                TextKey hide_zero { "memory.settings.hide_zero" };
                TextKey refresh_rate { "memory.settings.refresh_rate" };
            } settings{};

            struct TooltipKeys {
                TextKey allocated { "memory.tooltip.allocated" };
                TextKey allocations_copies { "memory.tooltip.allocations_copies" };
                TextKey cpu_title { "memory.tooltip.cpu_title" };
                TextKey dense_primary { "memory.tooltip.dense_primary" };
                TextKey device_local_gpu { "memory.tooltip.device_local_gpu" };
                TextKey ecs_registry { "memory.tooltip.ecs_registry" };
                TextKey gpu_title { "memory.tooltip.gpu_title" };
                TextKey host_mapped_mirror { "memory.tooltip.host_mapped_mirror" };
                TextKey host_mapped_mirrors { "memory.tooltip.host_mapped_mirrors" };
                TextKey items_entities { "memory.tooltip.items_entities" };
                TextKey os_vram_budget { "memory.tooltip.os_vram_budget" };
                TextKey os_vram_usage { "memory.tooltip.os_vram_usage" };
                TextKey peak_working_set { "memory.tooltip.peak_working_set" };
                TextKey physical_vram { "memory.tooltip.physical_vram" };
                TextKey private_commit { "memory.tooltip.private_commit" };
                TextKey resource_managers { "memory.tooltip.resource_managers" };
                TextKey scene_staging { "memory.tooltip.scene_staging" };
                TextKey share_domain { "memory.tooltip.share_domain" };
                TextKey sparse_aux { "memory.tooltip.sparse_aux" };
                TextKey system_ram { "memory.tooltip.system_ram" };
                TextKey tracked_buffers { "memory.tooltip.tracked_buffers" };
                TextKey tracked_engine_cpu { "memory.tooltip.tracked_engine_cpu" };
                TextKey tracked_images { "memory.tooltip.tracked_images" };
                TextKey vma_active { "memory.tooltip.vma_active" };
                TextKey vma_blocks { "memory.tooltip.vma_blocks" };
                TextKey vma_unused { "memory.tooltip.vma_unused" };
                TextKey working_set { "memory.tooltip.working_set" };
            } tooltip{};

            TextKey breakdown_card { "memory.breakdown_card" };
            TextKey col_resource { "memory.col_resource" };
            TextKey col_share { "memory.col_share" };
            TextKey col_size { "memory.col_size" };
            TextKey collapse_groups { "memory.collapse_groups" };
            TextKey copy_all_tip { "memory.copy_all_tip" };
            TextKey cpu_tracked_section { "memory.cpu_tracked_section" };
            TextKey ecs_registry { "memory.ecs_registry" };
            TextKey empty_filtered { "memory.empty_filtered" };
            TextKey expand_groups { "memory.expand_groups" };
            TextKey filter_allocations { "memory.filter_allocations" };
            TextKey gpu_allocations_section { "memory.gpu_allocations_section" };
            TextKey gpu_buffers { "memory.gpu_buffers" };
            TextKey images_targets { "memory.images_targets" };
            TextKey overview_card { "memory.overview_card" };
            TextKey pause_updates { "memory.pause_updates" };
            TextKey ram_label { "memory.ram_label" };
            TextKey refresh_tip { "memory.refresh_tip" };
            TextKey resource_managers { "memory.resource_managers" };
            TextKey resume_updates { "memory.resume_updates" };
            TextKey scene_staging { "memory.scene_staging" };
            TextKey settings_tip { "memory.settings_tip" };
            TextKey tab_cpu { "memory.tab_cpu" };
            TextKey tab_gpu { "memory.tab_gpu" };
            TextKey vma_active_blocks { "memory.vma_active_blocks" };
            TextKey vram_label { "memory.vram_label" };
            TextKey window { "memory.window" };
        } memory{};

        struct SettingsKeys {
            struct CullingKeys {
                struct DevicesKeys {
                    TextKey cpu { "settings.culling.devices.cpu" };
                    TextKey dir_shadow { "settings.culling.devices.dir_shadow" };
                    TextKey geometry { "settings.culling.devices.geometry" };
                    TextKey gpu { "settings.culling.devices.gpu" };
                    TextKey point_light { "settings.culling.devices.point_light" };
                    TextKey point_shadow { "settings.culling.devices.point_shadow" };
                    TextKey section { "settings.culling.devices.section" };
                    TextKey spot_light { "settings.culling.devices.spot_light" };
                    TextKey spot_shadow { "settings.culling.devices.spot_shadow" };
                } devices{};

                struct FrustumKeys {
                    TextKey chunk { "settings.culling.frustum.chunk" };
                    TextKey global { "settings.culling.frustum.global" };
                    TextKey mesh { "settings.culling.frustum.mesh" };
                    TextKey meshlet { "settings.culling.frustum.meshlet" };
                    TextKey model { "settings.culling.frustum.model" };
                    TextKey point_lights { "settings.culling.frustum.point_lights" };
                    TextKey spot_lights { "settings.culling.frustum.spot_lights" };
                } frustum{};

                struct LodKeys {
                    TextKey dir_shadow { "settings.culling.lod.dir_shadow" };
                    TextKey geometry { "settings.culling.lod.geometry" };
                    TextKey point_shadow { "settings.culling.lod.point_shadow" };
                    TextKey section { "settings.culling.lod.section" };
                    TextKey spot_shadow { "settings.culling.lod.spot_shadow" };
                } lod{};

                struct OcclusionKeys {
                    TextKey build_hiz { "settings.culling.occlusion.build_hiz" };
                    TextKey chunk { "settings.culling.occlusion.chunk" };
                    TextKey global { "settings.culling.occlusion.global" };
                    TextKey mesh { "settings.culling.occlusion.mesh" };
                    TextKey meshlet { "settings.culling.occlusion.meshlet" };
                    TextKey model { "settings.culling.occlusion.model" };
                    TextKey point_lights { "settings.culling.occlusion.point_lights" };
                    TextKey spot_lights { "settings.culling.occlusion.spot_lights" };
                } occlusion{};

                struct SpatialKeys {
                    TextKey dir_shadow { "settings.culling.spatial.dir_shadow" };
                    TextKey geometry { "settings.culling.spatial.geometry" };
                    TextKey morton_bvh { "settings.culling.spatial.morton_bvh" };
                    TextKey none { "settings.culling.spatial.none" };
                    TextKey point_shadow { "settings.culling.spatial.point_shadow" };
                    TextKey section { "settings.culling.spatial.section" };
                    TextKey spot_shadow { "settings.culling.spatial.spot_shadow" };
                    TextKey static_bvh { "settings.culling.spatial.static_bvh" };
                } spatial{};

                TextKey card { "settings.culling.card" };
                TextKey meshlet_cone { "settings.culling.meshlet_cone" };
            } culling{};

            struct DebugKeys {
                struct BillboardsKeys {
                    TextKey cameras { "settings.debug.billboards.cameras" };
                    TextKey directional { "settings.debug.billboards.directional" };
                    TextKey point { "settings.debug.billboards.point" };
                    TextKey section { "settings.debug.billboards.section" };
                    TextKey spot { "settings.debug.billboards.spot" };
                } billboards{};

                struct ClustersKeys {
                    TextKey opaque { "settings.debug.clusters.opaque" };
                    TextKey section { "settings.debug.clusters.section" };
                    TextKey transparent { "settings.debug.clusters.transparent" };
                } clusters{};

                struct GeomWireframesKeys {
                    TextKey mesh_aabb { "settings.debug.geom_wireframes.mesh_aabb" };
                    TextKey mesh_sphere { "settings.debug.geom_wireframes.mesh_sphere" };
                    TextKey meshlet_aabb { "settings.debug.geom_wireframes.meshlet_aabb" };
                    TextKey meshlet_cone { "settings.debug.geom_wireframes.meshlet_cone" };
                    TextKey meshlet_sphere { "settings.debug.geom_wireframes.meshlet_sphere" };
                    TextKey morton_chunk { "settings.debug.geom_wireframes.morton_chunk" };
                    TextKey section { "settings.debug.geom_wireframes.section" };
                    TextKey static_chunk { "settings.debug.geom_wireframes.static_chunk" };
                } geom_wireframes{};

                struct GridKeys {
                    TextKey axis_thickness { "settings.debug.grid.axis_thickness" };
                    TextKey axis_x { "settings.debug.grid.axis_x" };
                    TextKey axis_y { "settings.debug.grid.axis_y" };
                    TextKey axis_z { "settings.debug.grid.axis_z" };
                    TextKey color { "settings.debug.grid.color" };
                    TextKey enable { "settings.debug.grid.enable" };
                    TextKey fade_distance { "settings.debug.grid.fade_distance" };
                    TextKey line_thickness { "settings.debug.grid.line_thickness" };
                    TextKey plane_xy { "settings.debug.grid.plane_xy" };
                    TextKey plane_xz { "settings.debug.grid.plane_xz" };
                    TextKey plane_yz { "settings.debug.grid.plane_yz" };
                    TextKey scale { "settings.debug.grid.scale" };
                    TextKey section { "settings.debug.grid.section" };
                } grid{};

                struct LightWireframesKeys {
                    TextKey point_aabb { "settings.debug.light_wireframes.point_aabb" };
                    TextKey point_sphere { "settings.debug.light_wireframes.point_sphere" };
                    TextKey section { "settings.debug.light_wireframes.section" };
                    TextKey spot_aabb { "settings.debug.light_wireframes.spot_aabb" };
                    TextKey spot_cone { "settings.debug.light_wireframes.spot_cone" };
                    TextKey spot_pyramid { "settings.debug.light_wireframes.spot_pyramid" };
                    TextKey spot_sphere { "settings.debug.light_wireframes.spot_sphere" };
                } light_wireframes{};

                struct OutlineKeys {
                    TextKey hierarchy { "settings.debug.outline.hierarchy" };
                    TextKey primary_color { "settings.debug.outline.primary_color" };
                    TextKey secondary_color { "settings.debug.outline.secondary_color" };
                    TextKey section { "settings.debug.outline.section" };
                    TextKey selected { "settings.debug.outline.selected" };
                    TextKey thickness { "settings.debug.outline.thickness" };
                } outline{};

                struct PhysicsKeys {
                    TextKey section { "settings.debug.physics.section" };
                    TextKey wireframe { "settings.debug.physics.wireframe" };
                } physics{};

                TextKey camera { "settings.debug.camera" };
                TextKey card { "settings.debug.card" };
            } debug{};

            struct PipelineKeys {
                struct DeferredInfoKeys {
                    TextKey gbuffer_active { "settings.pipeline.deferred_info.gbuffer_active" };
                    TextKey mode { "settings.pipeline.deferred_info.mode" };
                    TextKey section { "settings.pipeline.deferred_info.section" };
                } deferred_info{};

                struct FwplusKeys {
                    struct AlgoKeys {
                        TextKey bitmatrix { "settings.pipeline.fwplus.algo.bitmatrix" };
                        TextKey double_culling { "settings.pipeline.fwplus.algo.double_culling" };
                        TextKey linked_list { "settings.pipeline.fwplus.algo.linked_list" };
                        TextKey radix_sort { "settings.pipeline.fwplus.algo.radix_sort" };
                    } algo{};

                    struct DispatchKeys {
                        TextKey collaborative { "settings.pipeline.fwplus.dispatch.collaborative" };
                        TextKey native { "settings.pipeline.fwplus.dispatch.native" };
                    } dispatch{};

                    struct HelpKeys {
                        struct DbacKeys {
                            TextKey desc { "settings.pipeline.fwplus.help.dbac.desc" };
                            TextKey title { "settings.pipeline.fwplus.help.dbac.title" };
                        } dbac{};

                        struct DbbcKeys {
                            TextKey desc { "settings.pipeline.fwplus.help.dbbc.desc" };
                            TextKey title { "settings.pipeline.fwplus.help.dbbc.title" };
                        } dbbc{};

                        struct DbcKeys {
                            TextKey desc { "settings.pipeline.fwplus.help.dbc.desc" };
                            TextKey title { "settings.pipeline.fwplus.help.dbc.title" };
                        } dbc{};

                        struct DhacKeys {
                            TextKey desc { "settings.pipeline.fwplus.help.dhac.desc" };
                            TextKey title { "settings.pipeline.fwplus.help.dhac.title" };
                        } dhac{};

                        struct DhbacKeys {
                            TextKey desc { "settings.pipeline.fwplus.help.dhbac.desc" };
                            TextKey title { "settings.pipeline.fwplus.help.dhbac.title" };
                        } dhbac{};

                        struct VfcKeys {
                            TextKey desc { "settings.pipeline.fwplus.help.vfc.desc" };
                            TextKey title { "settings.pipeline.fwplus.help.vfc.title" };
                        } vfc{};

                        TextKey title { "settings.pipeline.fwplus.help.title" };
                    } help{};

                    struct ShapeKeys {
                        TextKey frustum { "settings.pipeline.fwplus.shape.frustum" };
                        TextKey volume { "settings.pipeline.fwplus.shape.volume" };
                    } shape{};

                    struct SlicingKeys {
                        TextKey linear { "settings.pipeline.fwplus.slicing.linear" };
                        TextKey logarithmic { "settings.pipeline.fwplus.slicing.logarithmic" };
                    } slicing{};

                    struct TechKeys {
                        TextKey dbac { "settings.pipeline.fwplus.tech.dbac" };
                        TextKey dbbc { "settings.pipeline.fwplus.tech.dbbc" };
                        TextKey dbc { "settings.pipeline.fwplus.tech.dbc" };
                        TextKey dhac { "settings.pipeline.fwplus.tech.dhac" };
                        TextKey dhbac { "settings.pipeline.fwplus.tech.dhbac" };
                        TextKey vfc { "settings.pipeline.fwplus.tech.vfc" };
                    } tech{};

                    struct ThreadsKeys {
                        TextKey threads_32 { "settings.pipeline.fwplus.threads.threads_32" };
                        TextKey threads_64 { "settings.pipeline.fwplus.threads.threads_64" };
                    } threads{};

                    TextKey collab_threads { "settings.pipeline.fwplus.collab_threads" };
                    TextKey culling_path { "settings.pipeline.fwplus.culling_path" };
                    TextKey culling_shape { "settings.pipeline.fwplus.culling_shape" };
                    TextKey dhbac_hiz_mip { "settings.pipeline.fwplus.dhbac_hiz_mip" };
                    TextKey dispatch_mode { "settings.pipeline.fwplus.dispatch_mode" };
                    TextKey max_slices { "settings.pipeline.fwplus.max_slices" };
                    TextKey opaque_culling { "settings.pipeline.fwplus.opaque_culling" };
                    TextKey section { "settings.pipeline.fwplus.section" };
                    TextKey slicing_mode { "settings.pipeline.fwplus.slicing_mode" };
                    TextKey technique { "settings.pipeline.fwplus.technique" };
                    TextKey tile_size { "settings.pipeline.fwplus.tile_size" };
                    TextKey transparent_culling { "settings.pipeline.fwplus.transparent_culling" };
                } fwplus{};

                struct LightingKeys {
                    TextKey ambient { "settings.pipeline.lighting.ambient" };
                    TextKey directional { "settings.pipeline.lighting.directional" };
                    TextKey emissive { "settings.pipeline.lighting.emissive" };
                    TextKey emissive_ao { "settings.pipeline.lighting.emissive_ao" };
                    TextKey point { "settings.pipeline.lighting.point" };
                    TextKey section { "settings.pipeline.lighting.section" };
                    TextKey spot { "settings.pipeline.lighting.spot" };
                } lighting{};

                struct ResolutionKeys {
                    TextKey full_hd { "settings.pipeline.resolution.full_hd" };
                    TextKey qhd_2k { "settings.pipeline.resolution.qhd_2k" };
                    TextKey uhd_4k { "settings.pipeline.resolution.uhd_4k" };
                    TextKey uhd_8k { "settings.pipeline.resolution.uhd_8k" };
                    TextKey viewport { "settings.pipeline.resolution.viewport" };
                } resolution{};

                struct ScalingKeys {
                    TextKey aspect_fit { "settings.pipeline.scaling.aspect_fit" };
                    TextKey fill { "settings.pipeline.scaling.fill" };
                } scaling{};

                TextKey architecture { "settings.pipeline.architecture" };
                TextKey card { "settings.pipeline.card" };
                TextKey deferred { "settings.pipeline.deferred" };
                TextKey forward_plus { "settings.pipeline.forward_plus" };
                TextKey msaa { "settings.pipeline.msaa" };
                TextKey msaa_1x { "settings.pipeline.msaa_1x" };
                TextKey output_section { "settings.pipeline.output_section" };
                TextKey render_resolution { "settings.pipeline.render_resolution" };
                TextKey viewport_scaling { "settings.pipeline.viewport_scaling" };
            } pipeline{};

            struct PostprocessKeys {
                struct BloomKeys {
                    TextKey enable { "settings.postprocess.bloom.enable" };
                    TextKey exposure { "settings.postprocess.bloom.exposure" };
                    TextKey filter_radius { "settings.postprocess.bloom.filter_radius" };
                    TextKey knee { "settings.postprocess.bloom.knee" };
                    TextKey strength { "settings.postprocess.bloom.strength" };
                    TextKey threshold { "settings.postprocess.bloom.threshold" };
                } bloom{};

                struct SsaoKeys {
                    TextKey apply_lights { "settings.postprocess.ssao.apply_lights" };
                    TextKey bias { "settings.postprocess.ssao.bias" };
                    TextKey depth_sharpness { "settings.postprocess.ssao.depth_sharpness" };
                    TextKey enable { "settings.postprocess.ssao.enable" };
                    TextKey intensity { "settings.postprocess.ssao.intensity" };
                    TextKey max_distance { "settings.postprocess.ssao.max_distance" };
                    TextKey radius { "settings.postprocess.ssao.radius" };
                    TextKey sample_count { "settings.postprocess.ssao.sample_count" };
                } ssao{};

                TextKey card { "settings.postprocess.card" };
            } postprocess{};

            TextKey window { "settings.window" };
        } settings{};

        struct StatisticsKeys {
            struct ResourcesKeys {
                TextKey draw_commands { "statistics.resources.draw_commands" };
                TextKey draw_commands_tip { "statistics.resources.draw_commands_tip" };
                TextKey fragment_shader { "statistics.resources.fragment_shader" };
                TextKey fwplus_clusters { "statistics.resources.fwplus_clusters" };
                TextKey fwplus_clusters_tip { "statistics.resources.fwplus_clusters_tip" };
                TextKey lighting_section { "statistics.resources.lighting_section" };
                TextKey lights_vis_tot { "statistics.resources.lights_vis_tot" };
                TextKey max_triangles { "statistics.resources.max_triangles" };
                TextKey max_vertices { "statistics.resources.max_vertices" };
                TextKey mesh_dist_tip { "statistics.resources.mesh_dist_tip" };
                TextKey mesh_shader { "statistics.resources.mesh_shader" };
                TextKey mesh_shader_inv { "statistics.resources.mesh_shader_inv" };
                TextKey mesh_shader_tip { "statistics.resources.mesh_shader_tip" };
                TextKey opaque { "statistics.resources.opaque" };
                TextKey opaque_off_tip { "statistics.resources.opaque_off_tip" };
                TextKey scene_section { "statistics.resources.scene_section" };
                TextKey shaders_section { "statistics.resources.shaders_section" };
                TextKey shadow_casting { "statistics.resources.shadow_casting" };
                TextKey shadow_casting_tip { "statistics.resources.shadow_casting_tip" };
                TextKey shadow_views { "statistics.resources.shadow_views" };
                TextKey shadow_views_tip { "statistics.resources.shadow_views_tip" };
                TextKey task_dist_tip { "statistics.resources.task_dist_tip" };
                TextKey task_shader { "statistics.resources.task_shader" };
                TextKey traditional { "statistics.resources.traditional" };
                TextKey traditional_tip { "statistics.resources.traditional_tip" };
                TextKey transparent { "statistics.resources.transparent" };
                TextKey transparent_off_tip { "statistics.resources.transparent_off_tip" };
                TextKey transparent_shared_tip { "statistics.resources.transparent_shared_tip" };
                TextKey unique_meshes { "statistics.resources.unique_meshes" };
                TextKey unique_meshes_tip { "statistics.resources.unique_meshes_tip" };
                TextKey unique_models { "statistics.resources.unique_models" };
                TextKey unique_models_tip { "statistics.resources.unique_models_tip" };
                TextKey vertex_shader { "statistics.resources.vertex_shader" };
            } resources{};

            struct TooltipKeys {
                TextKey chunk_title { "statistics.tooltip.chunk_title" };
                TextKey clipper_delta { "statistics.tooltip.clipper_delta" };
                TextKey clipper_input { "statistics.tooltip.clipper_input" };
                TextKey culled_backface { "statistics.tooltip.culled_backface" };
                TextKey culled_frustum { "statistics.tooltip.culled_frustum" };
                TextKey culled_hiz { "statistics.tooltip.culled_hiz" };
                TextKey culled_parent { "statistics.tooltip.culled_parent" };
                TextKey culled_subpixel { "statistics.tooltip.culled_subpixel" };
                TextKey culled_total { "statistics.tooltip.culled_total" };
                TextKey draw_commands { "statistics.tooltip.draw_commands" };
                TextKey emitted_surviving { "statistics.tooltip.emitted_surviving" };
                TextKey final_visible_tris { "statistics.tooltip.final_visible_tris" };
                TextKey fs_invocations { "statistics.tooltip.fs_invocations" };
                TextKey hw_subtitle { "statistics.tooltip.hw_subtitle" };
                TextKey hw_title { "statistics.tooltip.hw_title" };
                TextKey ia_primitives { "statistics.tooltip.ia_primitives" };
                TextKey ia_vertices { "statistics.tooltip.ia_vertices" };
                TextKey mesh_subtitle { "statistics.tooltip.mesh_subtitle" };
                TextKey mesh_title { "statistics.tooltip.mesh_title" };
                TextKey meshlet_sub_off { "statistics.tooltip.meshlet_sub_off" };
                TextKey meshlet_sub_on { "statistics.tooltip.meshlet_sub_on" };
                TextKey meshlet_title { "statistics.tooltip.meshlet_title" };
                TextKey model_title { "statistics.tooltip.model_title" };
                TextKey morton_bvh_chunks { "statistics.tooltip.morton_bvh_chunks" };
                TextKey na_cpu { "statistics.tooltip.na_cpu" };
                TextKey pass_group_summary { "statistics.tooltip.pass_group_summary" };
                TextKey scene_lod0_meshlets { "statistics.tooltip.scene_lod0_meshlets" };
                TextKey static_bvh_chunks { "statistics.tooltip.static_bvh_chunks" };
                TextKey task_tested { "statistics.tooltip.task_tested" };
                TextKey total_in_domain { "statistics.tooltip.total_in_domain" };
                TextKey total_instances { "statistics.tooltip.total_instances" };
                TextKey unique_assets { "statistics.tooltip.unique_assets" };
                TextKey unique_submeshes { "statistics.tooltip.unique_submeshes" };
                TextKey visible_meshes { "statistics.tooltip.visible_meshes" };
                TextKey visible_models { "statistics.tooltip.visible_models" };
                TextKey visible_surviving { "statistics.tooltip.visible_surviving" };
                TextKey vs_invocations { "statistics.tooltip.vs_invocations" };
            } tooltip{};

            TextKey cat_all { "statistics.cat_all" };
            TextKey cat_dir_shadow { "statistics.cat_dir_shadow" };
            TextKey cat_point_shadow { "statistics.cat_point_shadow" };
            TextKey cat_scene { "statistics.cat_scene" };
            TextKey cat_spot_shadow { "statistics.cat_spot_shadow" };
            TextKey col_culled { "statistics.col_culled" };
            TextKey col_pass { "statistics.col_pass" };
            TextKey col_share_pct { "statistics.col_share_pct" };
            TextKey col_stage { "statistics.col_stage" };
            TextKey col_tris { "statistics.col_tris" };
            TextKey col_visible_total { "statistics.col_visible_total" };
            TextKey collapse_groups { "statistics.collapse_groups" };
            TextKey copy_csv_tip { "statistics.copy_csv_tip" };
            TextKey disabled { "statistics.disabled" };
            TextKey dist_off { "statistics.dist_off" };
            TextKey empty_passes { "statistics.empty_passes" };
            TextKey every_frame { "statistics.every_frame" };
            TextKey expand_groups { "statistics.expand_groups" };
            TextKey filter_passes { "statistics.filter_passes" };
            TextKey off { "statistics.off" };
            TextKey overview_card { "statistics.overview_card" };
            TextKey passes_card { "statistics.passes_card" };
            TextKey pause_tip { "statistics.pause_tip" };
            TextKey refresh_rate { "statistics.refresh_rate" };
            TextKey resume_tip { "statistics.resume_tip" };
            TextKey settings_tip { "statistics.settings_tip" };
            TextKey shared { "statistics.shared" };
            TextKey stage_meshes { "statistics.stage_meshes" };
            TextKey stage_meshlets { "statistics.stage_meshlets" };
            TextKey stage_models { "statistics.stage_models" };
            TextKey stage_triangles { "statistics.stage_triangles" };
            TextKey window { "statistics.window" };
        } statistics{};

        struct ViewportKeys {
            struct DebugKeys {
                TextKey all_combined { "viewport.debug.all_combined" };
                TextKey enable { "viewport.debug.enable" };
                TextKey entity_id { "viewport.debug.entity_id" };
                TextKey lod_level { "viewport.debug.lod_level" };
                TextKey material_type { "viewport.debug.material_type" };
                TextKey mesh_index { "viewport.debug.mesh_index" };
                TextKey meshlet_index { "viewport.debug.meshlet_index" };
                TextKey mode_section { "viewport.debug.mode_section" };
                TextKey pipeline_type { "viewport.debug.pipeline_type" };
                TextKey section { "viewport.debug.section" };
                TextKey tile_light_count { "viewport.debug.tile_light_count" };
                TextKey tile_slice_count { "viewport.debug.tile_slice_count" };
                TextKey triangle_index { "viewport.debug.triangle_index" };
            } debug{};

            struct GizmoKeys {
                TextKey enable_snapping { "viewport.gizmo.enable_snapping" };
                TextKey entity { "viewport.gizmo.entity" };
                TextKey local { "viewport.gizmo.local" };
                TextKey mesh { "viewport.gizmo.mesh" };
                TextKey operation { "viewport.gizmo.operation" };
                TextKey rotate { "viewport.gizmo.rotate" };
                TextKey scale { "viewport.gizmo.scale" };
                TextKey selection_target { "viewport.gizmo.selection_target" };
                TextKey snapping { "viewport.gizmo.snapping" };
                TextKey transform_space { "viewport.gizmo.transform_space" };
                TextKey translate { "viewport.gizmo.translate" };
                TextKey world { "viewport.gizmo.world" };
            } gizmo{};

            struct ImageKeys {
                TextKey ambient_occlusion { "viewport.image.ambient_occlusion" };
                TextKey aspect_fit { "viewport.image.aspect_fit" };
                TextKey bloom { "viewport.image.bloom" };
                TextKey color { "viewport.image.color" };
                TextKey depth_pyramid_max { "viewport.image.depth_pyramid_max" };
                TextKey depth_pyramid_min { "viewport.image.depth_pyramid_min" };
                TextKey dir_depth_atlas { "viewport.image.dir_depth_atlas" };
                TextKey dir_hzb_max { "viewport.image.dir_hzb_max" };
                TextKey dir_hzb_min { "viewport.image.dir_hzb_min" };
                TextKey dir_static_depth_atlas { "viewport.image.dir_static_depth_atlas" };
                TextKey dir_static_trans_color { "viewport.image.dir_static_trans_color" };
                TextKey dir_static_trans_depth { "viewport.image.dir_static_trans_depth" };
                TextKey dir_trans_color { "viewport.image.dir_trans_color" };
                TextKey dir_trans_depth { "viewport.image.dir_trans_depth" };
                TextKey emissive { "viewport.image.emissive" };
                TextKey fill_viewport { "viewport.image.fill_viewport" };
                TextKey gbuffer_section { "viewport.image.gbuffer_section" };
                TextKey main { "viewport.image.main" };
                TextKey metallic { "viewport.image.metallic" };
                TextKey mip { "viewport.image.mip" };
                TextKey mipchain_section { "viewport.image.mipchain_section" };
                TextKey normal { "viewport.image.normal" };
                TextKey point_hzb_max { "viewport.image.point_hzb_max" };
                TextKey point_hzb_min { "viewport.image.point_hzb_min" };
                TextKey point_trans_color { "viewport.image.point_trans_color" };
                TextKey point_trans_depth { "viewport.image.point_trans_depth" };
                TextKey preview_atlas { "viewport.image.preview_atlas" };
                TextKey render_target { "viewport.image.render_target" };
                TextKey roughness { "viewport.image.roughness" };
                TextKey shadows_section { "viewport.image.shadows_section" };
                TextKey spot_hzb_max { "viewport.image.spot_hzb_max" };
                TextKey spot_hzb_min { "viewport.image.spot_hzb_min" };
                TextKey spot_trans_color { "viewport.image.spot_trans_color" };
                TextKey spot_trans_depth { "viewport.image.spot_trans_depth" };
                TextKey ssao { "viewport.image.ssao" };
                TextKey transparent_accum { "viewport.image.transparent_accum" };
                TextKey transparent_reveal { "viewport.image.transparent_reveal" };
                TextKey viewport_scaling { "viewport.image.viewport_scaling" };
                TextKey wboit_section { "viewport.image.wboit_section" };
            } image{};

            TextKey debug_tip { "viewport.debug_tip" };
            TextKey gizmo_tip { "viewport.gizmo_tip" };
            TextKey image_tip { "viewport.image_tip" };
            TextKey target_unavailable { "viewport.target_unavailable" };
            TextKey title_animation { "viewport.title_animation" };
            TextKey title_material { "viewport.title_material" };
            TextKey title_model { "viewport.title_model" };
            TextKey title_scene { "viewport.title_scene" };
        } viewport{};
    };

    inline constexpr LocalizationKeys keys{};
}
