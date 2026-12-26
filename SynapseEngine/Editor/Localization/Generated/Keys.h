// AUTO-GENERATED from Editor/Localization/Languages/en.json. Do not edit manually.
// Run `xmake locgen` to regenerate after updating en.json.

#pragma once
#include "Editor/Localization/TextKey.h"

namespace Syn
{
    struct LocalizationKeys {
        struct AnimationKeys {
            struct HierarchyKeys {
                struct SortKeys {
                    TextKey bones_desc { "animation.hierarchy.sort.bones_desc" };
                    TextKey duration_desc { "animation.hierarchy.sort.duration_desc" };
                    TextKey frames_desc { "animation.hierarchy.sort.frames_desc" };
                    TextKey id_asc { "animation.hierarchy.sort.id_asc" };
                    TextKey id_desc { "animation.hierarchy.sort.id_desc" };
                    TextKey memory_desc { "animation.hierarchy.sort.memory_desc" };
                    TextKey name_asc { "animation.hierarchy.sort.name_asc" };
                    TextKey name_desc { "animation.hierarchy.sort.name_desc" };
                } sort{};

                struct TooltipKeys {
                    TextKey animated_bones { "animation.hierarchy.tooltip.animated_bones" };
                    TextKey duration { "animation.hierarchy.tooltip.duration" };
                    TextKey frames { "animation.hierarchy.tooltip.frames" };
                    TextKey id { "animation.hierarchy.tooltip.id" };
                    TextKey kind_animated_bone { "animation.hierarchy.tooltip.kind_animated_bone" };
                    TextKey kind_root { "animation.hierarchy.tooltip.kind_root" };
                    TextKey kind_static_node { "animation.hierarchy.tooltip.kind_static_node" };
                    TextKey node_index { "animation.hierarchy.tooltip.node_index" };
                    TextKey path { "animation.hierarchy.tooltip.path" };
                    TextKey position_keys { "animation.hierarchy.tooltip.position_keys" };
                    TextKey rotation_keys { "animation.hierarchy.tooltip.rotation_keys" };
                    TextKey sample_rate { "animation.hierarchy.tooltip.sample_rate" };
                    TextKey scale_keys { "animation.hierarchy.tooltip.scale_keys" };
                    TextKey skeleton_nodes { "animation.hierarchy.tooltip.skeleton_nodes" };
                    TextKey track_index { "animation.hierarchy.tooltip.track_index" };
                    TextKey type { "animation.hierarchy.tooltip.type" };
                    TextKey vram { "animation.hierarchy.tooltip.vram" };
                } tooltip{};

                TextKey animations_card { "animation.hierarchy.animations_card" };
                TextKey animations_window { "animation.hierarchy.animations_window" };
                TextKey col_bones { "animation.hierarchy.col_bones" };
                TextKey col_duration { "animation.hierarchy.col_duration" };
                TextKey col_id { "animation.hierarchy.col_id" };
                TextKey col_name { "animation.hierarchy.col_name" };
                TextKey empty_filtered { "animation.hierarchy.empty_filtered" };
                TextKey empty_loaded { "animation.hierarchy.empty_loaded" };
                TextKey empty_no_anim { "animation.hierarchy.empty_no_anim" };
                TextKey empty_no_nodes { "animation.hierarchy.empty_no_nodes" };
                TextKey nodes_card { "animation.hierarchy.nodes_card" };
                TextKey nodes_window { "animation.hierarchy.nodes_window" };
                TextKey refresh_tip { "animation.hierarchy.refresh_tip" };
                TextKey search_animations { "animation.hierarchy.search_animations" };
                TextKey search_nodes { "animation.hierarchy.search_nodes" };
                TextKey settings_tip { "animation.hierarchy.settings_tip" };
                TextKey settings_title { "animation.hierarchy.settings_title" };
                TextKey switch_grid_tip { "animation.hierarchy.switch_grid_tip" };
                TextKey switch_list_tip { "animation.hierarchy.switch_list_tip" };
            } hierarchy{};

            struct PropertiesKeys {
                TextKey allocated_vram { "animation.properties.allocated_vram" };
                TextKey animated_bones { "animation.properties.animated_bones" };
                TextKey animation_id { "animation.properties.animation_id" };
                TextKey animation_name { "animation.properties.animation_name" };
                TextKey base_model { "animation.properties.base_model" };
                TextKey bone_transform_card { "animation.properties.bone_transform_card" };
                TextKey bound_radius { "animation.properties.bound_radius" };
                TextKey channel { "animation.properties.channel" };
                TextKey delete_key { "animation.properties.delete_key" };
                TextKey duration { "animation.properties.duration" };
                TextKey frame { "animation.properties.frame" };
                TextKey frames { "animation.properties.frames" };
                TextKey global_bounds { "animation.properties.global_bounds" };
                TextKey insert_key_fmt { "animation.properties.insert_key_fmt" };
                TextKey jump_playhead { "animation.properties.jump_playhead" };
                TextKey key_index { "animation.properties.key_index" };
                TextKey keyframe_card { "animation.properties.keyframe_card" };
                TextKey no_selection { "animation.properties.no_selection" };
                TextKey node_index { "animation.properties.node_index" };
                TextKey node_name { "animation.properties.node_name" };
                TextKey node_type { "animation.properties.node_type" };
                TextKey overview_card { "animation.properties.overview_card" };
                TextKey parent_node { "animation.properties.parent_node" };
                TextKey pos_short { "animation.properties.pos_short" };
                TextKey position { "animation.properties.position" };
                TextKey position_keys { "animation.properties.position_keys" };
                TextKey reset_edits { "animation.properties.reset_edits" };
                TextKey rot_short { "animation.properties.rot_short" };
                TextKey rotation { "animation.properties.rotation" };
                TextKey rotation_keys { "animation.properties.rotation_keys" };
                TextKey sample_rate { "animation.properties.sample_rate" };
                TextKey scale { "animation.properties.scale" };
                TextKey scale_keys { "animation.properties.scale_keys" };
                TextKey scale_short { "animation.properties.scale_short" };
                TextKey search_placeholder { "animation.properties.search_placeholder" };
                TextKey selected_node_card { "animation.properties.selected_node_card" };
                TextKey source_path { "animation.properties.source_path" };
                TextKey tick_rate { "animation.properties.tick_rate" };
                TextKey time { "animation.properties.time" };
                TextKey track { "animation.properties.track" };
                TextKey track_index { "animation.properties.track_index" };
                TextKey window { "animation.properties.window" };
            } properties{};
        } animation{};

        struct AudioKeys {
            struct HierarchyKeys {
                struct SortKeys {
                    TextKey duration_desc { "audio.hierarchy.sort.duration_desc" };
                    TextKey id_asc { "audio.hierarchy.sort.id_asc" };
                    TextKey id_desc { "audio.hierarchy.sort.id_desc" };
                    TextKey memory_desc { "audio.hierarchy.sort.memory_desc" };
                    TextKey name_asc { "audio.hierarchy.sort.name_asc" };
                    TextKey name_desc { "audio.hierarchy.sort.name_desc" };
                    TextKey sample_rate_desc { "audio.hierarchy.sort.sample_rate_desc" };
                } sort{};

                struct TooltipKeys {
                    TextKey channels { "audio.hierarchy.tooltip.channels" };
                    TextKey cpu_ram { "audio.hierarchy.tooltip.cpu_ram" };
                    TextKey duration { "audio.hierarchy.tooltip.duration" };
                    TextKey format { "audio.hierarchy.tooltip.format" };
                    TextKey id { "audio.hierarchy.tooltip.id" };
                    TextKey path { "audio.hierarchy.tooltip.path" };
                    TextKey sample_rate { "audio.hierarchy.tooltip.sample_rate" };
                } tooltip{};

                TextKey card { "audio.hierarchy.card" };
                TextKey col_duration { "audio.hierarchy.col_duration" };
                TextKey col_name { "audio.hierarchy.col_name" };
                TextKey col_ram { "audio.hierarchy.col_ram" };
                TextKey col_rate { "audio.hierarchy.col_rate" };
                TextKey empty_filtered { "audio.hierarchy.empty_filtered" };
                TextKey empty_loaded { "audio.hierarchy.empty_loaded" };
                TextKey refresh_tip { "audio.hierarchy.refresh_tip" };
                TextKey search_clips { "audio.hierarchy.search_clips" };
                TextKey settings_tip { "audio.hierarchy.settings_tip" };
                TextKey settings_title { "audio.hierarchy.settings_title" };
                TextKey switch_grid_tip { "audio.hierarchy.switch_grid_tip" };
                TextKey switch_list_tip { "audio.hierarchy.switch_list_tip" };
                TextKey window { "audio.hierarchy.window" };
            } hierarchy{};

            struct PlayerKeys {
                TextKey db_guides { "audio.player.db_guides" };
                TextKey default_title { "audio.player.default_title" };
                TextKey empty { "audio.player.empty" };
                TextKey fit_tip { "audio.player.fit_tip" };
                TextKey jump_end_tip { "audio.player.jump_end_tip" };
                TextKey jump_start_tip { "audio.player.jump_start_tip" };
                TextKey live_level_meter { "audio.player.live_level_meter" };
                TextKey loop_off_tip { "audio.player.loop_off_tip" };
                TextKey loop_on_tip { "audio.player.loop_on_tip" };
                TextKey mirrored { "audio.player.mirrored" };
                TextKey no_selection { "audio.player.no_selection" };
                TextKey pause_tip { "audio.player.pause_tip" };
                TextKey play_tip { "audio.player.play_tip" };
                TextKey settings_tip { "audio.player.settings_tip" };
                TextKey settings_title { "audio.player.settings_title" };
                TextKey skip_back_fmt { "audio.player.skip_back_fmt" };
                TextKey skip_forward_fmt { "audio.player.skip_forward_fmt" };
                TextKey skip_step { "audio.player.skip_step" };
                TextKey speed_tip { "audio.player.speed_tip" };
                TextKey stereo_lr { "audio.player.stereo_lr" };
                TextKey stop_tip { "audio.player.stop_tip" };
                TextKey waveform_card { "audio.player.waveform_card" };
                TextKey waveform_display { "audio.player.waveform_display" };
                TextKey window { "audio.player.window" };
            } player{};

            struct PropertiesKeys {
                TextKey asset_name { "audio.properties.asset_name" };
                TextKey audio_id { "audio.properties.audio_id" };
                TextKey channels { "audio.properties.channels" };
                TextKey container { "audio.properties.container" };
                TextKey crest_factor { "audio.properties.crest_factor" };
                TextKey decoded_bitrate { "audio.properties.decoded_bitrate" };
                TextKey duration { "audio.properties.duration" };
                TextKey format_card { "audio.properties.format_card" };
                TextKey memory_card { "audio.properties.memory_card" };
                TextKey no_selection { "audio.properties.no_selection" };
                TextKey non_spatialized_2d { "audio.properties.non_spatialized_2d" };
                TextKey overview_card { "audio.properties.overview_card" };
                TextKey pcm_buffer { "audio.properties.pcm_buffer" };
                TextKey pcm_float32 { "audio.properties.pcm_float32" };
                TextKey peak_level { "audio.properties.peak_level" };
                TextKey rms_loudness { "audio.properties.rms_loudness" };
                TextKey sample_format { "audio.properties.sample_format" };
                TextKey sample_rate { "audio.properties.sample_rate" };
                TextKey search_placeholder { "audio.properties.search_placeholder" };
                TextKey signal_card { "audio.properties.signal_card" };
                TextKey source_path { "audio.properties.source_path" };
                TextKey spatialization { "audio.properties.spatialization" };
                TextKey spatialized_3d { "audio.properties.spatialized_3d" };
                TextKey total_cpu_ram { "audio.properties.total_cpu_ram" };
                TextKey total_frames { "audio.properties.total_frames" };
                TextKey waveform_buffer { "audio.properties.waveform_buffer" };
                TextKey waveform_cache { "audio.properties.waveform_cache" };
                TextKey window { "audio.properties.window" };
            } properties{};
        } audio{};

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
            TextKey clear_search { "common.clear_search" };
            TextKey collapse_all { "common.collapse_all" };
            TextKey copied { "common.copied" };
            TextKey copy { "common.copy" };
            TextKey copy_name { "common.copy_name" };
            TextKey copy_path { "common.copy_path" };
            TextKey delete_item { "common.delete_item" };
            TextKey empty { "common.empty" };
            TextKey expand_all { "common.expand_all" };
            TextKey grid { "common.grid" };
            TextKey grid_view { "common.grid_view" };
            TextKey hide_item { "common.hide_item" };
            TextKey list { "common.list" };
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
            TextKey select { "common.select" };
            TextKey settings { "common.settings" };
            TextKey show_item { "common.show_item" };
            TextKey sort_by { "common.sort_by" };
            TextKey speed { "common.speed" };
            TextKey step_backward { "common.step_backward" };
            TextKey step_forward { "common.step_forward" };
            TextKey stop { "common.stop" };
            TextKey thumbnail_size { "common.thumbnail_size" };
            TextKey unlock_selection { "common.unlock_selection" };
            TextKey unmute { "common.unmute" };
            TextKey view_mode { "common.view_mode" };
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

        struct MainMenuKeys {
            TextKey about { "main_menu.about" };
            TextKey documentation { "main_menu.documentation" };
            TextKey edit { "main_menu.edit" };
            TextKey file { "main_menu.file" };
            TextKey help { "main_menu.help" };
            TextKey language { "main_menu.language" };
            TextKey load_scene { "main_menu.load_scene" };
            TextKey new_scene { "main_menu.new_scene" };
            TextKey redo { "main_menu.redo" };
            TextKey save_scene { "main_menu.save_scene" };
            TextKey settings { "main_menu.settings" };
            TextKey tools { "main_menu.tools" };
            TextKey undo { "main_menu.undo" };
            TextKey view { "main_menu.view" };
        } main_menu{};

        struct MaterialKeys {
            struct HierarchyKeys {
                struct CreateModalKeys {
                    TextKey create { "material.hierarchy.create_modal.create" };
                    TextKey menu_item { "material.hierarchy.create_modal.menu_item" };
                    TextKey placeholder { "material.hierarchy.create_modal.placeholder" };
                    TextKey title { "material.hierarchy.create_modal.title" };
                } create_modal{};

                struct MenuKeys {
                    TextKey duplicate { "material.hierarchy.menu.duplicate" };
                } menu{};

                struct SortKeys {
                    TextKey id_asc { "material.hierarchy.sort.id_asc" };
                    TextKey id_desc { "material.hierarchy.sort.id_desc" };
                    TextKey name_asc { "material.hierarchy.sort.name_asc" };
                    TextKey name_desc { "material.hierarchy.sort.name_desc" };
                } sort{};

                struct TooltipKeys {
                    TextKey id { "material.hierarchy.tooltip.id" };
                    TextKey path { "material.hierarchy.tooltip.path" };
                } tooltip{};

                TextKey add { "material.hierarchy.add" };
                TextKey add_tip { "material.hierarchy.add_tip" };
                TextKey card { "material.hierarchy.card" };
                TextKey col_id { "material.hierarchy.col_id" };
                TextKey col_name { "material.hierarchy.col_name" };
                TextKey empty_filtered { "material.hierarchy.empty_filtered" };
                TextKey empty_loaded { "material.hierarchy.empty_loaded" };
                TextKey refresh_tip { "material.hierarchy.refresh_tip" };
                TextKey search_materials { "material.hierarchy.search_materials" };
                TextKey settings_tip { "material.hierarchy.settings_tip" };
                TextKey settings_title { "material.hierarchy.settings_title" };
                TextKey switch_grid_tip { "material.hierarchy.switch_grid_tip" };
                TextKey switch_list_tip { "material.hierarchy.switch_list_tip" };
                TextKey window { "material.hierarchy.window" };
            } hierarchy{};

            struct PropertiesKeys {
                struct SlotKeys {
                    TextKey albedo { "material.properties.slot.albedo" };
                    TextKey ambient_occlusion { "material.properties.slot.ambient_occlusion" };
                    TextKey clearcoat { "material.properties.slot.clearcoat" };
                    TextKey clearcoat_normal { "material.properties.slot.clearcoat_normal" };
                    TextKey clearcoat_roughness { "material.properties.slot.clearcoat_roughness" };
                    TextKey emissive { "material.properties.slot.emissive" };
                    TextKey metallic_roughness { "material.properties.slot.metallic_roughness" };
                    TextKey metalness { "material.properties.slot.metalness" };
                    TextKey normal { "material.properties.slot.normal" };
                    TextKey opacity { "material.properties.slot.opacity" };
                    TextKey roughness { "material.properties.slot.roughness" };
                    TextKey specular { "material.properties.slot.specular" };
                    TextKey specular_color { "material.properties.slot.specular_color" };
                } slot{};

                TextKey alpha_tested { "material.properties.alpha_tested" };
                TextKey ao_strength { "material.properties.ao_strength" };
                TextKey base_color { "material.properties.base_color" };
                TextKey base_section { "material.properties.base_section" };
                TextKey cc_roughness { "material.properties.cc_roughness" };
                TextKey clear_texture_tip { "material.properties.clear_texture_tip" };
                TextKey clearcoat { "material.properties.clearcoat" };
                TextKey clearcoat_section { "material.properties.clearcoat_section" };
                TextKey default_sampler { "material.properties.default_sampler" };
                TextKey double_sided { "material.properties.double_sided" };
                TextKey emissive_color { "material.properties.emissive_color" };
                TextKey emissive_intensity { "material.properties.emissive_intensity" };
                TextKey filter_textures { "material.properties.filter_textures" };
                TextKey flags_section { "material.properties.flags_section" };
                TextKey identity_section { "material.properties.identity_section" };
                TextKey ior { "material.properties.ior" };
                TextKey material_label { "material.properties.material_label" };
                TextKey metallic_section { "material.properties.metallic_section" };
                TextKey metalness { "material.properties.metalness" };
                TextKey no_selection { "material.properties.no_selection" };
                TextKey no_texture_assigned { "material.properties.no_texture_assigned" };
                TextKey resource_id { "material.properties.resource_id" };
                TextKey roughness { "material.properties.roughness" };
                TextKey sampler_label { "material.properties.sampler_label" };
                TextKey search_placeholder { "material.properties.search_placeholder" };
                TextKey specular_color { "material.properties.specular_color" };
                TextKey specular_factor { "material.properties.specular_factor" };
                TextKey surface_card { "material.properties.surface_card" };
                TextKey texture_label { "material.properties.texture_label" };
                TextKey textures_card { "material.properties.textures_card" };
                TextKey transparent { "material.properties.transparent" };
                TextKey uv_scale { "material.properties.uv_scale" };
                TextKey window { "material.properties.window" };
            } properties{};
        } material{};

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

        struct ModelKeys {
            struct HierarchyKeys {
                struct SortKeys {
                    TextKey id_asc { "model.hierarchy.sort.id_asc" };
                    TextKey id_desc { "model.hierarchy.sort.id_desc" };
                    TextKey memory_desc { "model.hierarchy.sort.memory_desc" };
                    TextKey meshes_desc { "model.hierarchy.sort.meshes_desc" };
                    TextKey name_asc { "model.hierarchy.sort.name_asc" };
                    TextKey name_desc { "model.hierarchy.sort.name_desc" };
                    TextKey triangles_desc { "model.hierarchy.sort.triangles_desc" };
                } sort{};

                struct TooltipKeys {
                    TextKey id { "model.hierarchy.tooltip.id" };
                    TextKey kind_group { "model.hierarchy.tooltip.kind_group" };
                    TextKey kind_mesh { "model.hierarchy.tooltip.kind_mesh" };
                    TextKey kind_root { "model.hierarchy.tooltip.kind_root" };
                    TextKey mesh_index { "model.hierarchy.tooltip.mesh_index" };
                    TextKey meshes { "model.hierarchy.tooltip.meshes" };
                    TextKey node_index { "model.hierarchy.tooltip.node_index" };
                    TextKey nodes { "model.hierarchy.tooltip.nodes" };
                    TextKey path { "model.hierarchy.tooltip.path" };
                    TextKey total_triangles { "model.hierarchy.tooltip.total_triangles" };
                    TextKey total_vertices { "model.hierarchy.tooltip.total_vertices" };
                    TextKey triangles { "model.hierarchy.tooltip.triangles" };
                    TextKey type { "model.hierarchy.tooltip.type" };
                    TextKey vertices { "model.hierarchy.tooltip.vertices" };
                    TextKey vram { "model.hierarchy.tooltip.vram" };
                } tooltip{};

                TextKey col_id { "model.hierarchy.col_id" };
                TextKey col_meshes { "model.hierarchy.col_meshes" };
                TextKey col_name { "model.hierarchy.col_name" };
                TextKey col_triangles { "model.hierarchy.col_triangles" };
                TextKey empty_filtered { "model.hierarchy.empty_filtered" };
                TextKey empty_loaded { "model.hierarchy.empty_loaded" };
                TextKey empty_no_model { "model.hierarchy.empty_no_model" };
                TextKey empty_no_nodes { "model.hierarchy.empty_no_nodes" };
                TextKey internal_window { "model.hierarchy.internal_window" };
                TextKey models_card { "model.hierarchy.models_card" };
                TextKey models_window { "model.hierarchy.models_window" };
                TextKey nodes_card { "model.hierarchy.nodes_card" };
                TextKey refresh_tip { "model.hierarchy.refresh_tip" };
                TextKey reset_all_transforms { "model.hierarchy.reset_all_transforms" };
                TextKey reset_node_transform { "model.hierarchy.reset_node_transform" };
                TextKey search_models { "model.hierarchy.search_models" };
                TextKey search_nodes { "model.hierarchy.search_nodes" };
                TextKey settings_tip { "model.hierarchy.settings_tip" };
                TextKey settings_title { "model.hierarchy.settings_title" };
                TextKey switch_grid_tip { "model.hierarchy.switch_grid_tip" };
                TextKey switch_list_tip { "model.hierarchy.switch_list_tip" };
            } hierarchy{};

            struct PropertiesKeys {
                TextKey allocated_vram { "model.properties.allocated_vram" };
                TextKey bound_radius { "model.properties.bound_radius" };
                TextKey global_bounds { "model.properties.global_bounds" };
                TextKey local_bounds { "model.properties.local_bounds" };
                TextKey lod_chain { "model.properties.lod_chain" };
                TextKey lod_level_fmt { "model.properties.lod_level_fmt" };
                TextKey material { "model.properties.material" };
                TextKey mesh_index { "model.properties.mesh_index" };
                TextKey meshlets_lod0 { "model.properties.meshlets_lod0" };
                TextKey model_id { "model.properties.model_id" };
                TextKey model_name { "model.properties.model_name" };
                TextKey no_selection { "model.properties.no_selection" };
                TextKey node_index { "model.properties.node_index" };
                TextKey node_name { "model.properties.node_name" };
                TextKey node_type { "model.properties.node_type" };
                TextKey overview_card { "model.properties.overview_card" };
                TextKey parent_node { "model.properties.parent_node" };
                TextKey position { "model.properties.position" };
                TextKey reset_all { "model.properties.reset_all" };
                TextKey reset_all_node_transforms { "model.properties.reset_all_node_transforms" };
                TextKey reset_node { "model.properties.reset_node" };
                TextKey rotation { "model.properties.rotation" };
                TextKey scale { "model.properties.scale" };
                TextKey search_placeholder { "model.properties.search_placeholder" };
                TextKey selected_node_card { "model.properties.selected_node_card" };
                TextKey source_path { "model.properties.source_path" };
                TextKey total_meshes { "model.properties.total_meshes" };
                TextKey total_nodes { "model.properties.total_nodes" };
                TextKey transform_card { "model.properties.transform_card" };
                TextKey triangles_lod0 { "model.properties.triangles_lod0" };
                TextKey vertices { "model.properties.vertices" };
                TextKey window { "model.properties.window" };
            } properties{};
        } model{};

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
                TextKey transparent_picking { "settings.debug.transparent_picking" };
            } debug{};

            struct EnvironmentKeys {
                struct ModeKeys {
                    TextKey cubemap { "settings.environment.mode.cubemap" };
                    TextKey equirectangular { "settings.environment.mode.equirectangular" };
                    TextKey octahedral { "settings.environment.mode.octahedral" };
                } mode{};

                TextKey ambient_intensity { "settings.environment.ambient_intensity" };
                TextKey card { "settings.environment.card" };
                TextKey enable { "settings.environment.enable" };
                TextKey enable_sky { "settings.environment.enable_sky" };
                TextKey sky_exposure_ev { "settings.environment.sky_exposure_ev" };
                TextKey sky_intensity { "settings.environment.sky_intensity" };
                TextKey sky_mode { "settings.environment.sky_mode" };
                TextKey sky_rotation { "settings.environment.sky_rotation" };
                TextKey sky_tint { "settings.environment.sky_tint" };
            } environment{};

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

                    struct ShadingModeKeys {
                        TextKey depth_equals { "settings.pipeline.fwplus.shading_mode.depth_equals" };
                        TextKey visibility_buffer { "settings.pipeline.fwplus.shading_mode.visibility_buffer" };
                    } shading_mode{};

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
                    TextKey opaque_shading { "settings.pipeline.fwplus.opaque_shading" };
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
                TextKey reverse_z { "settings.pipeline.reverse_z" };
                TextKey viewport_scaling { "settings.pipeline.viewport_scaling" };
            } pipeline{};

            struct PostprocessKeys {
                struct BloomKeys {
                    TextKey enable { "settings.postprocess.bloom.enable" };
                    TextKey filter_radius { "settings.postprocess.bloom.filter_radius" };
                    TextKey knee { "settings.postprocess.bloom.knee" };
                    TextKey max_mips { "settings.postprocess.bloom.max_mips" };
                    TextKey scatter { "settings.postprocess.bloom.scatter" };
                    TextKey strength { "settings.postprocess.bloom.strength" };
                    TextKey threshold { "settings.postprocess.bloom.threshold" };
                } bloom{};

                struct SsaoKeys {
                    struct AlgoKeys {
                        TextKey hbao { "settings.postprocess.ssao.algo.hbao" };
                        TextKey ssao { "settings.postprocess.ssao.algo.ssao" };
                    } algo{};

                    TextKey algorithm { "settings.postprocess.ssao.algorithm" };
                    TextKey apply_lights { "settings.postprocess.ssao.apply_lights" };
                    TextKey bias { "settings.postprocess.ssao.bias" };
                    TextKey depth_sharpness { "settings.postprocess.ssao.depth_sharpness" };
                    TextKey enable { "settings.postprocess.ssao.enable" };
                    TextKey hbao_bias { "settings.postprocess.ssao.hbao_bias" };
                    TextKey hbao_directions { "settings.postprocess.ssao.hbao_directions" };
                    TextKey hbao_max_radius_px { "settings.postprocess.ssao.hbao_max_radius_px" };
                    TextKey hbao_steps { "settings.postprocess.ssao.hbao_steps" };
                    TextKey intensity { "settings.postprocess.ssao.intensity" };
                    TextKey max_distance { "settings.postprocess.ssao.max_distance" };
                    TextKey radius { "settings.postprocess.ssao.radius" };
                    TextKey sample_count { "settings.postprocess.ssao.sample_count" };
                } ssao{};

                struct TonemappingKeys {
                    struct AlgoKeys {
                        TextKey aces { "settings.postprocess.tonemapping.algo.aces" };
                        TextKey agx { "settings.postprocess.tonemapping.algo.agx" };
                        TextKey exponential { "settings.postprocess.tonemapping.algo.exponential" };
                        TextKey pbr_neutral { "settings.postprocess.tonemapping.algo.pbr_neutral" };
                        TextKey reinhard { "settings.postprocess.tonemapping.algo.reinhard" };
                    } algo{};

                    TextKey algorithm { "settings.postprocess.tonemapping.algorithm" };
                    TextKey enable { "settings.postprocess.tonemapping.enable" };
                    TextKey exposure { "settings.postprocess.tonemapping.exposure" };
                    TextKey gamma { "settings.postprocess.tonemapping.gamma" };
                } tonemapping{};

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

        struct TextureKeys {
            struct HierarchyKeys {
                struct SortKeys {
                    TextKey id_asc { "texture.hierarchy.sort.id_asc" };
                    TextKey id_desc { "texture.hierarchy.sort.id_desc" };
                    TextKey memory_desc { "texture.hierarchy.sort.memory_desc" };
                    TextKey name_asc { "texture.hierarchy.sort.name_asc" };
                    TextKey name_desc { "texture.hierarchy.sort.name_desc" };
                    TextKey resolution_desc { "texture.hierarchy.sort.resolution_desc" };
                } sort{};

                struct TooltipKeys {
                    TextKey id { "texture.hierarchy.tooltip.id" };
                    TextKey mip_levels { "texture.hierarchy.tooltip.mip_levels" };
                    TextKey path { "texture.hierarchy.tooltip.path" };
                    TextKey resolution { "texture.hierarchy.tooltip.resolution" };
                    TextKey vram { "texture.hierarchy.tooltip.vram" };
                } tooltip{};

                TextKey card { "texture.hierarchy.card" };
                TextKey col_id { "texture.hierarchy.col_id" };
                TextKey col_name { "texture.hierarchy.col_name" };
                TextKey col_resolution { "texture.hierarchy.col_resolution" };
                TextKey col_vram { "texture.hierarchy.col_vram" };
                TextKey empty_filtered { "texture.hierarchy.empty_filtered" };
                TextKey empty_loaded { "texture.hierarchy.empty_loaded" };
                TextKey refresh_tip { "texture.hierarchy.refresh_tip" };
                TextKey search_textures { "texture.hierarchy.search_textures" };
                TextKey settings_tip { "texture.hierarchy.settings_tip" };
                TextKey settings_title { "texture.hierarchy.settings_title" };
                TextKey switch_grid_tip { "texture.hierarchy.switch_grid_tip" };
                TextKey switch_list_tip { "texture.hierarchy.switch_list_tip" };
                TextKey window { "texture.hierarchy.window" };
            } hierarchy{};

            struct PropertiesKeys {
                TextKey allocated_vram { "texture.properties.allocated_vram" };
                TextKey array_layers { "texture.properties.array_layers" };
                TextKey asset_name { "texture.properties.asset_name" };
                TextKey auto_cache { "texture.properties.auto_cache" };
                TextKey block_compressed { "texture.properties.block_compressed" };
                TextKey color_space { "texture.properties.color_space" };
                TextKey compression { "texture.properties.compression" };
                TextKey dimensions { "texture.properties.dimensions" };
                TextKey disabled { "texture.properties.disabled" };
                TextKey effective_rate { "texture.properties.effective_rate" };
                TextKey enabled { "texture.properties.enabled" };
                TextKey format_card { "texture.properties.format_card" };
                TextKey image_type { "texture.properties.image_type" };
                TextKey level_plural { "texture.properties.level_plural" };
                TextKey level_singular { "texture.properties.level_singular" };
                TextKey memory_card { "texture.properties.memory_card" };
                TextKey mip_levels { "texture.properties.mip_levels" };
                TextKey no_selection { "texture.properties.no_selection" };
                TextKey overview_card { "texture.properties.overview_card" };
                TextKey pixel_format { "texture.properties.pixel_format" };
                TextKey samples { "texture.properties.samples" };
                TextKey search_placeholder { "texture.properties.search_placeholder" };
                TextKey source_path { "texture.properties.source_path" };
                TextKey texel_count { "texture.properties.texel_count" };
                TextKey texture_id { "texture.properties.texture_id" };
                TextKey uncompressed { "texture.properties.uncompressed" };
                TextKey window { "texture.properties.window" };
            } properties{};
        } texture{};

        struct TitlebarKeys {
            TextKey animation { "titlebar.animation" };
            TextKey audio { "titlebar.audio" };
            TextKey material { "titlebar.material" };
            TextKey model { "titlebar.model" };
            TextKey more_workspaces { "titlebar.more_workspaces" };
            TextKey scene { "titlebar.scene" };
            TextKey texture { "titlebar.texture" };
            TextKey video { "titlebar.video" };
            TextKey workspaces_header { "titlebar.workspaces_header" };
        } titlebar{};

        struct VideoKeys {
            struct HierarchyKeys {
                struct SortKeys {
                    TextKey duration_desc { "video.hierarchy.sort.duration_desc" };
                    TextKey frame_rate_desc { "video.hierarchy.sort.frame_rate_desc" };
                    TextKey id_asc { "video.hierarchy.sort.id_asc" };
                    TextKey id_desc { "video.hierarchy.sort.id_desc" };
                    TextKey memory_desc { "video.hierarchy.sort.memory_desc" };
                    TextKey name_asc { "video.hierarchy.sort.name_asc" };
                    TextKey name_desc { "video.hierarchy.sort.name_desc" };
                    TextKey resolution_desc { "video.hierarchy.sort.resolution_desc" };
                } sort{};

                struct TooltipKeys {
                    TextKey container { "video.hierarchy.tooltip.container" };
                    TextKey duration { "video.hierarchy.tooltip.duration" };
                    TextKey frame_rate { "video.hierarchy.tooltip.frame_rate" };
                    TextKey id { "video.hierarchy.tooltip.id" };
                    TextKey paused { "video.hierarchy.tooltip.paused" };
                    TextKey playing { "video.hierarchy.tooltip.playing" };
                    TextKey resolution { "video.hierarchy.tooltip.resolution" };
                    TextKey source { "video.hierarchy.tooltip.source" };
                    TextKey status { "video.hierarchy.tooltip.status" };
                    TextKey vram { "video.hierarchy.tooltip.vram" };
                } tooltip{};

                struct UrlModalKeys {
                    TextKey load { "video.hierarchy.url_modal.load" };
                    TextKey placeholder { "video.hierarchy.url_modal.placeholder" };
                    TextKey prompt { "video.hierarchy.url_modal.prompt" };
                    TextKey title { "video.hierarchy.url_modal.title" };
                } url_modal{};

                TextKey add_tip { "video.hierarchy.add_tip" };
                TextKey card { "video.hierarchy.card" };
                TextKey col_duration { "video.hierarchy.col_duration" };
                TextKey col_fps { "video.hierarchy.col_fps" };
                TextKey col_name { "video.hierarchy.col_name" };
                TextKey col_resolution { "video.hierarchy.col_resolution" };
                TextKey empty_filtered { "video.hierarchy.empty_filtered" };
                TextKey empty_loaded { "video.hierarchy.empty_loaded" };
                TextKey load_file_menu { "video.hierarchy.load_file_menu" };
                TextKey load_video { "video.hierarchy.load_video" };
                TextKey open_url_menu { "video.hierarchy.open_url_menu" };
                TextKey refresh_tip { "video.hierarchy.refresh_tip" };
                TextKey search_clips { "video.hierarchy.search_clips" };
                TextKey settings_tip { "video.hierarchy.settings_tip" };
                TextKey settings_title { "video.hierarchy.settings_title" };
                TextKey switch_grid_tip { "video.hierarchy.switch_grid_tip" };
                TextKey switch_list_tip { "video.hierarchy.switch_list_tip" };
                TextKey window { "video.hierarchy.window" };
            } hierarchy{};

            struct PlayerKeys {
                TextKey aspect_fit { "video.player.aspect_fit" };
                TextKey decoding { "video.player.decoding" };
                TextKey default_title { "video.player.default_title" };
                TextKey empty { "video.player.empty" };
                TextKey fill { "video.player.fill" };
                TextKey frame_hud { "video.player.frame_hud" };
                TextKey jump_start_tip { "video.player.jump_start_tip" };
                TextKey loop_off_tip { "video.player.loop_off_tip" };
                TextKey loop_on_tip { "video.player.loop_on_tip" };
                TextKey no_selection { "video.player.no_selection" };
                TextKey pause_tip { "video.player.pause_tip" };
                TextKey play_tip { "video.player.play_tip" };
                TextKey playback_card { "video.player.playback_card" };
                TextKey safe_guides { "video.player.safe_guides" };
                TextKey settings_tip { "video.player.settings_tip" };
                TextKey settings_title { "video.player.settings_title" };
                TextKey skip_back_fmt { "video.player.skip_back_fmt" };
                TextKey skip_forward_fmt { "video.player.skip_forward_fmt" };
                TextKey skip_step { "video.player.skip_step" };
                TextKey speed_tip { "video.player.speed_tip" };
                TextKey step_frame_tip { "video.player.step_frame_tip" };
                TextKey stop_tip { "video.player.stop_tip" };
                TextKey switch_aspect_fit_tip { "video.player.switch_aspect_fit_tip" };
                TextKey switch_fill_tip { "video.player.switch_fill_tip" };
                TextKey viewport_scaling { "video.player.viewport_scaling" };
                TextKey window { "video.player.window" };
            } player{};

            struct PropertiesKeys {
                TextKey active_frame_vram { "video.properties.active_frame_vram" };
                TextKey asset_name { "video.properties.asset_name" };
                TextKey bitrate { "video.properties.bitrate" };
                TextKey codec { "video.properties.codec" };
                TextKey codec_extradata { "video.properties.codec_extradata" };
                TextKey codec_unknown { "video.properties.codec_unknown" };
                TextKey container { "video.properties.container" };
                TextKey current_position { "video.properties.current_position" };
                TextKey decode_pipeline { "video.properties.decode_pipeline" };
                TextKey decoder_card { "video.properties.decoder_card" };
                TextKey duration { "video.properties.duration" };
                TextKey frame_rate { "video.properties.frame_rate" };
                TextKey live_unknown { "video.properties.live_unknown" };
                TextKey local_file { "video.properties.local_file" };
                TextKey memory_card { "video.properties.memory_card" };
                TextKey mode_loop { "video.properties.mode_loop" };
                TextKey mode_once { "video.properties.mode_once" };
                TextKey network_stream { "video.properties.network_stream" };
                TextKey no_selection { "video.properties.no_selection" };
                TextKey overview_card { "video.properties.overview_card" };
                TextKey paused { "video.properties.paused" };
                TextKey pipeline_cpu { "video.properties.pipeline_cpu" };
                TextKey pipeline_gpu { "video.properties.pipeline_gpu" };
                TextKey pixel_format { "video.properties.pixel_format" };
                TextKey playback_mode { "video.properties.playback_mode" };
                TextKey playback_state { "video.properties.playback_state" };
                TextKey playing { "video.properties.playing" };
                TextKey resolution { "video.properties.resolution" };
                TextKey search_placeholder { "video.properties.search_placeholder" };
                TextKey source_path { "video.properties.source_path" };
                TextKey source_type { "video.properties.source_type" };
                TextKey stream_card { "video.properties.stream_card" };
                TextKey total_frames { "video.properties.total_frames" };
                TextKey video_id { "video.properties.video_id" };
                TextKey window { "video.properties.window" };
            } properties{};
        } video{};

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
