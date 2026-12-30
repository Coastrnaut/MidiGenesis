# Per-area test list: generators (MG-652, RP-167 P4). Included by tests/CMakeLists.txt with include(), so
# CMAKE_CURRENT_SOURCE_DIR is tests/ and CMAKE_CURRENT_BINARY_DIR is the tests build directory. Moved verbatim
# from tests/CMakeLists.txt; register new tests of this area here.

# MG-254: Qt-free generator pipeline check (composition properties, provenance, locks, typed errors), every preset.
mg_test_program(mg_core_tests pipeline_core_check core_standalone/pipeline_check.cpp)
target_link_libraries(pipeline_core_check PRIVATE mg_core)
target_compile_definitions(pipeline_core_check PRIVATE MG_FIXTURE_DIR="${MG_FIXTURE_DIR}")
mg_apply_flags(pipeline_core_check)
add_test(NAME core.generator_pipeline COMMAND mg_core_tests pipeline_core_check)
set_tests_properties(core.generator_pipeline PROPERTIES PASS_REGULAR_EXPRESSION "pipeline_check: OK")
add_test(NAME cli.pipeline_run COMMAND midigenesis pipeline "${MG_FIXTURE_DIR}/pipeline/melody_bass.json" --out "${CMAKE_CURRENT_BINARY_DIR}/pipeline_melody_bass.mid")
set_tests_properties(cli.pipeline_run PROPERTIES PASS_REGULAR_EXPRESSION "stage both_leads op=merge.*pipeline sha256=[0-9a-f]+.*wrote")
add_test(NAME cli.pipeline_project_setup COMMAND midigenesis generate --seed 3 --out "${CMAKE_CURRENT_BINARY_DIR}/pipeline_project.mid"
         --project "${CMAKE_CURRENT_BINARY_DIR}/pipeline_project.mgproj")
set_tests_properties(cli.pipeline_project_setup PROPERTIES FIXTURES_SETUP mg_pipeline_project)
add_test(NAME cli.pipeline_project COMMAND midigenesis pipeline "${MG_FIXTURE_DIR}/pipeline/melody_bass.json"
         --project "${CMAKE_CURRENT_BINARY_DIR}/pipeline_project.mgproj" --out "${CMAKE_CURRENT_BINARY_DIR}/pipeline_project_out.mid")
set_tests_properties(cli.pipeline_project PROPERTIES FIXTURES_REQUIRED mg_pipeline_project
    PASS_REGULAR_EXPRESSION "output lead_dev track=[0-9]+ removed=[0-9]+ added=[0-9]+.*wrote")
add_test(NAME cli.pipeline_reject COMMAND midigenesis pipeline "${MG_FIXTURE_DIR}/pipeline/bad_forward_ref.json")
set_tests_properties(cli.pipeline_reject PROPERTIES WILL_FAIL TRUE)
add_test(NAME cli.pipeline_reject_code COMMAND midigenesis pipeline "${MG_FIXTURE_DIR}/pipeline/bad_forward_ref.json")
set_tests_properties(cli.pipeline_reject_code PROPERTIES PASS_REGULAR_EXPRESSION "\\[pipeline\\.unknown_layer\\]")

# MG-256: Qt-free generator browser check (query, preview, export, pins) and CLI strategies/preview, every preset.
mg_test_program(mg_core_tests strategy_browser_check core_standalone/strategy_browser_check.cpp)
target_link_libraries(strategy_browser_check PRIVATE mg_core)
target_compile_definitions(strategy_browser_check PRIVATE MG_FIXTURE_DIR="${MG_FIXTURE_DIR}")
mg_apply_flags(strategy_browser_check)
add_test(NAME core.strategy_browser COMMAND mg_core_tests strategy_browser_check)
set_tests_properties(core.strategy_browser PROPERTIES PASS_REGULAR_EXPRESSION "strategy_browser_check: OK")
# MG-3024 (CX011-0029): the strategy response flags a flat strategy; planted reports are refused.
mg_test_program(mg_core_tests strategy_response_check core_standalone/strategy_response_check.cpp)
target_link_libraries(strategy_response_check PRIVATE mg_core)
mg_apply_flags(strategy_response_check)
add_test(NAME backlog.mg_3024.ac01_flat_response_flagged COMMAND mg_core_tests strategy_response_check flat responsive)
set_tests_properties(backlog.mg_3024.ac01_flat_response_flagged PROPERTIES PASS_REGULAR_EXPRESSION "strategy_response_check: OK flat responsive" TIMEOUT 300)
add_test(NAME backlog.mg_3024.ac01_planted COMMAND mg_core_tests strategy_response_check planted)
set_tests_properties(backlog.mg_3024.ac01_planted PROPERTIES PASS_REGULAR_EXPRESSION "strategy_response_check: OK planted [(]4 rejected[)]" TIMEOUT 300)
add_test(NAME cli.strategies_search COMMAND midigenesis strategies --search euclid --role drums)
set_tests_properties(cli.strategies_search PROPERTIES PASS_REGULAR_EXPRESSION "euclid_drum_layers\tdrums.*[0-9]+ strategies")
add_test(NAME cli.strategies_pins COMMAND midigenesis strategies --search contour_arch --pins "${MG_FIXTURE_DIR}/pipeline/pins.json")
set_tests_properties(cli.strategies_pins PROPERTIES PASS_REGULAR_EXPRESSION "contour_arch\t[^\n]*\tpinned=42\n1 strategies")
add_test(NAME cli.strategies_filters COMMAND midigenesis strategies --category bass --seed-policy independent --include-disabled)
set_tests_properties(cli.strategies_filters PROPERTIES PASS_REGULAR_EXPRESSION "\tbass\tindependent\t.*\n[1-9][0-9]* strategies")
add_test(NAME cli.strategies_bad_policy COMMAND midigenesis strategies --seed-policy sometimes)
set_tests_properties(cli.strategies_bad_policy PROPERTIES PASS_REGULAR_EXPRESSION "\\[browser\\.bad_seed_policy\\]")
add_test(NAME cli.preview_export COMMAND midigenesis preview contour_arch --seed 3 --param density=2 --out "${CMAKE_CURRENT_BINARY_DIR}/preview_contour_arch.mid")
set_tests_properties(cli.preview_export PROPERTIES PASS_REGULAR_EXPRESSION "preview contour_arch v1 role=lead seed=3 bars=0\\+8 notes=[0-9]+ sha256=[0-9a-f]+\nwrote ")
add_test(NAME cli.preview_pins COMMAND midigenesis preview contour_arch --pins "${MG_FIXTURE_DIR}/pipeline/pins.json")
set_tests_properties(cli.preview_pins PROPERTIES PASS_REGULAR_EXPRESSION "preview contour_arch v1 role=lead seed=42 ")
add_test(NAME cli.preview_reject COMMAND midigenesis preview contour_arch --param no_such_param=1)
set_tests_properties(cli.preview_reject PROPERTIES PASS_REGULAR_EXPRESSION "\\[pipeline\\.bad_param\\]")
add_test(NAME cli.preview_pins_bad COMMAND midigenesis preview contour_arch --pins "${MG_FIXTURE_DIR}/pipeline/pins_bad.json")
set_tests_properties(cli.preview_pins_bad PROPERTIES PASS_REGULAR_EXPRESSION "\\[pins\\.unknown_strategy\\]")

# MG-296: visual feed and projectM driver (Qt-free, every preset). The driver runs against an in-process stub of
# the libprojectM entry points: a stub result, never a real-integration result.
mg_test_program(mg_core_tests visual_feed_check core_standalone/visual_feed_check.cpp)
target_link_libraries(visual_feed_check PRIVATE mg_core)
mg_apply_flags(visual_feed_check)
add_test(NAME core.visual_feed COMMAND mg_core_tests visual_feed_check)
set_tests_properties(core.visual_feed PROPERTIES PASS_REGULAR_EXPRESSION "visual_feed_check: OK")
# MG-296 timestamp alignment test: the CLI writes the package + feed of a generated piece; an independent
# standard-library oracle re-derives every frame range and cue (zero tolerance). Separate from the opt-in
# observed projectM integration (label real-projectm, below).
set(MG_FEED_WORK "${CMAKE_CURRENT_BINARY_DIR}/visual_feed_pkg")
add_test(NAME cli.av_package COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>" "-DWORK=${MG_FEED_WORK}"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/av_package_test.cmake")
set_tests_properties(cli.av_package PROPERTIES FIXTURES_SETUP visual_feed_pkg PASS_REGULAR_EXPRESSION "av .* feed_frames=[0-9]+")
# C++ oracle since MG-861: mg_oracle_visual feed (tests/oracles/fileformat).
add_test(NAME oracle.visual_feed_alignment COMMAND mg_oracle_visual feed "${MG_FEED_WORK}/pkg")
set_tests_properties(oracle.visual_feed_alignment PROPERTIES FIXTURES_REQUIRED visual_feed_pkg
    PASS_REGULAR_EXPRESSION "alignment ok: frames=[0-9]+ section_cues=[0-9]+ beat_cues=[0-9]+ mismatches=0")

# MG-295: production MIDI export (Qt-free, every preset). Reference export via the CLI, checked by an independent
# standard-library SMF reader written from the SMF 1.0 structure (not the product reader). The real DAW import is
# human-only (docs/guides/professional.md) and never a CTest result.
set(MG_PROD_FIX "${MG_FIXTURE_DIR}/production")
set(MG_PROD_WORK "${CMAKE_CURRENT_BINARY_DIR}/production_midi")
# MG-2116: generate --velocity-arc section: each section softest in its first bar; the arc of before without it.
mg_test_program(mg_core_tests velocity_arc_section_check core_standalone/velocity_arc_section_check.cpp)
target_link_libraries(velocity_arc_section_check PRIVATE mg_core)
mg_apply_flags(velocity_arc_section_check)
add_test(NAME backlog.cap_0500a.ac01_velocity_arc_section_start COMMAND mg_core_tests velocity_arc_section_check arc)
add_test(NAME backlog.cap_0500a.ac02_velocity_arc_song COMMAND mg_core_tests velocity_arc_section_check song)
add_test(NAME backlog.cap_0500a.ac03_velocity_arc_stored COMMAND mg_core_tests velocity_arc_section_check stored)
set_tests_properties(backlog.cap_0500a.ac01_velocity_arc_section_start backlog.cap_0500a.ac02_velocity_arc_song backlog.cap_0500a.ac03_velocity_arc_stored
                     PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "velocity_arc_section_check: [a-z]+ OK")
mg_test_program(mg_core_tests production_midi_check core_standalone/production_midi_check.cpp)
target_link_libraries(production_midi_check PRIVATE mg_core)
mg_apply_flags(production_midi_check)
add_test(NAME core.production_midi COMMAND mg_core_tests production_midi_check)
# Not RUN_SERIAL: its only shared thing was the fixed folder %TEMP%/mg_production_midi_check; TEMP, TMP and TMPDIR now
# point at its own folder in the build tree. The export time is printed, never asserted.
set(MG_PROD_TEMP "${CMAKE_CURRENT_BINARY_DIR}/production_midi_temp")
file(MAKE_DIRECTORY "${MG_PROD_TEMP}")
set_tests_properties(core.production_midi PROPERTIES PASS_REGULAR_EXPRESSION "production_midi_check: OK"
                     ENVIRONMENT "TEMP=${MG_PROD_TEMP};TMP=${MG_PROD_TEMP};TMPDIR=${MG_PROD_TEMP}")
# Research mismatch item 10 (C08): SMF v2 same-key overlap rewrites are reported to the caller (every preset).
mg_test_program(mg_core_tests smf_overlap_report_check core_standalone/smf_overlap_report_check.cpp)
target_link_libraries(smf_overlap_report_check PRIVATE mg_core)
mg_apply_flags(smf_overlap_report_check)
add_test(NAME core.smf_overlap_report COMMAND mg_core_tests smf_overlap_report_check)
set_tests_properties(core.smf_overlap_report PROPERTIES PASS_REGULAR_EXPRESSION "smf_overlap_report_check: OK")
# Research mismatch item 10 (C08): MGL MODULATE writes song key changes; notes unchanged (every preset).
mg_test_program(mg_core_tests mgl_modulate_key_check core_standalone/mgl_modulate_key_check.cpp)
target_link_libraries(mgl_modulate_key_check PRIVATE mg_core)
mg_apply_flags(mgl_modulate_key_check)
add_test(NAME core.mgl_modulate_key COMMAND mg_core_tests mgl_modulate_key_check "${MG_FIXTURE_DIR}")
set_tests_properties(core.mgl_modulate_key PROPERTIES PASS_REGULAR_EXPRESSION "mgl_modulate_key_check: OK")
# MG-1271: Qt-free check that renaming a track or section leaves realised notes unchanged with position-keyed cells.
mg_test_program(mg_core_tests mgl_rename_stable_check core_standalone/mgl_rename_stable_check.cpp)
target_link_libraries(mgl_rename_stable_check PRIVATE mg_core)
mg_apply_flags(mgl_rename_stable_check)
add_test(NAME core.mgl_rename_stable COMMAND mg_core_tests mgl_rename_stable_check)
set_tests_properties(core.mgl_rename_stable PROPERTIES PASS_REGULAR_EXPRESSION "mgl_rename_stable_check: OK")
# MG-3436: editing one plan cell leaves the MIDI file outside the cell byte-identical; planted outside changes are found.
mg_test_program(mg_core_tests mgl_cell_isolation_check core_standalone/mgl_cell_isolation_check.cpp)
target_link_libraries(mgl_cell_isolation_check PRIVATE mg_core)
mg_apply_flags(mgl_cell_isolation_check)
add_test(NAME core.mgl_cell_isolation COMMAND mg_core_tests mgl_cell_isolation_check)
set_tests_properties(core.mgl_cell_isolation PROPERTIES PASS_REGULAR_EXPRESSION "mgl_cell_isolation_check: OK")
add_test(NAME cli.midi_export COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>" "-DWORK=${MG_PROD_WORK}"
         "-DLANES=${MG_PROD_FIX}/lanes_expression.json" "-DMAP=${MG_PROD_FIX}/artmap_valid.json"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/midi_export_test.cmake")
set_tests_properties(cli.midi_export PROPERTIES FIXTURES_SETUP production_midi_pkg
    PASS_REGULAR_EXPRESSION "midi-export .* stems=[0-9]+ excluded=[0-9]+ keyswitches=[0-9]+ lane_events=[0-9]+ song_sha256=[0-9a-f]+")
# cli.midi_export_usage and cli.midi_export_missing_input: exact exit codes, tests/r6/end_user_paths/end_user_paths.cmake (MG-835).
add_test(NAME cli.midi_export_reserved_lane COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>" "-DWORK=${MG_PROD_WORK}"
         "-DARGS=--lanes|${MG_PROD_FIX}/lanes_reserved.json" "-DEXPECT_EXIT=5" "-DEXPECT_ERR=lanes\\.reserved_controller"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/midi_export_negative.cmake")
add_test(NAME cli.midi_export_bad_profile COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>" "-DWORK=${MG_PROD_WORK}"
         "-DARGS=--articulations|vendor-x" "-DEXPECT_EXIT=5" "-DEXPECT_ERR=artmap\\.unknown_profile"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/midi_export_negative.cmake")
add_test(NAME cli.midi_export_bad_map COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>" "-DWORK=${MG_PROD_WORK}"
         "-DARGS=--articulations|${MG_PROD_FIX}/artmap_bad_version.json" "-DEXPECT_EXIT=5" "-DEXPECT_ERR=artmap\\.version"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/midi_export_negative.cmake")
set_tests_properties(cli.midi_export_reserved_lane cli.midi_export_bad_profile cli.midi_export_bad_map PROPERTIES
    FIXTURES_REQUIRED production_midi_pkg PASS_REGULAR_EXPRESSION "midi_export_negative: OK")
# MG-1390: one muted track with music, one without; the song file, the stems, stems.json and the checklist agree.
add_test(NAME cli.midi_export.exclude_muted_song_file COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>"
         "-DORACLE=$<TARGET_FILE:mg_oracle_smf>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/midi_export_exclude_muted"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/midi_export_exclude_muted.cmake")
set_tests_properties(cli.midi_export.exclude_muted_song_file PROPERTIES TIMEOUT 120
    PASS_REGULAR_EXPRESSION "midi_export_exclude_muted: OK")
# MG-4194: A minor_pentatonic and A blues are written with A minor's key signature and named; the file reads back.
add_test(NAME cli.mg4194.key_signature COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>"
         "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg4194_key_signature_cli" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mg4194_key_signature_cli.cmake")
set_tests_properties(cli.mg4194.key_signature PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "mg4194_key_signature_cli: OK")
# MG-4195: export and midi-export name each muted part and whether it is in the MIDI files; the files do not change.
add_test(NAME cli.mg4195.muted_part COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>"
         "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg4195_muted_part_cli" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mg4195_muted_part_cli.cmake")
set_tests_properties(cli.mg4195.muted_part PROPERTIES TIMEOUT 180 PASS_REGULAR_EXPRESSION "mg4195_muted_part_cli: OK")
# MG-4292: midigenesis_ws export, mgl compile --out and the commands of midigenesis that write an existing song as MIDI name
# each muted part; the files do not change.
if(TARGET midigenesis_ws)
    add_test(NAME cli.mg4292.muted_part COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>" "-DWS=$<TARGET_FILE:midigenesis_ws>"
             "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg4292_muted_part_cli" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mg4292_muted_part_cli.cmake")
    set_tests_properties(cli.mg4292.muted_part PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "mg4292_muted_part_cli: OK")
endif()
# MG-1520: missing folders of --dir are made; a refused export leaves none behind.
add_test(NAME cli.midi_export.creates_folders COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>"
         "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/midi_export_creates_folders"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/midi_export_creates_folders.cmake")
set_tests_properties(cli.midi_export.creates_folders PROPERTIES TIMEOUT 120
    PASS_REGULAR_EXPRESSION "midi_export_creates_folders: OK")
# MG-1431: the preview of the articulation events lists what the export writes.
add_test(NAME cli.midi_export.articulation_preview_matches COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>"
         "-DORACLE=$<TARGET_FILE:mg_oracle_smf>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/midi_export_preview"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/midi_export_preview.cmake")
set_tests_properties(cli.midi_export.articulation_preview_matches PROPERTIES TIMEOUT 120
    PASS_REGULAR_EXPRESSION "midi_export_preview: OK")
# MG-2246: midi-export without program changes.
add_test(NAME cli.midi_export.no_program_changes COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>"
         "-DORACLE=$<TARGET_FILE:mg_oracle_smf>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/midi_export_no_program_changes"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/midi_export_no_program_changes.cmake")
set_tests_properties(cli.midi_export.no_program_changes PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "midi_export_no_program_changes: OK")
# MG-3555: midi-export --clips.
add_test(NAME cli.midi_export.clips COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>"
         "-DORACLE=$<TARGET_FILE:mg_oracle_smf>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/midi_export_clips"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/midi_export_clips.cmake")
set_tests_properties(cli.midi_export.clips PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "midi_export_clips: OK")
# MG-1523: the song as one MIDI track.
mg_test_program(mg_core_tests midi_format0_check core_standalone/midi_format0_check.cpp)
target_link_libraries(midi_format0_check PRIVATE mg_core)
mg_apply_flags(midi_format0_check)
add_test(NAME core.midi_format0 COMMAND mg_core_tests midi_format0_check)
set_tests_properties(core.midi_format0 PROPERTIES PASS_REGULAR_EXPRESSION "midi_format0_check: OK")
add_test(NAME cli.export_format0 COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>"
         "-DORACLE=$<TARGET_FILE:mg_oracle_smf>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/export_format0"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/export_format0.cmake")
set_tests_properties(cli.export_format0 PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "export_format0: OK")
# MG-3539: the DAW lane layouts, their file form and their commands.
mg_test_program(mg_core_tests daw_layout_check core_standalone/daw_layout_check.cpp)
target_link_libraries(daw_layout_check PRIVATE mg_core)
mg_apply_flags(daw_layout_check)
add_test(NAME core.daw_layout COMMAND mg_core_tests daw_layout_check)
set_tests_properties(core.daw_layout PROPERTIES PASS_REGULAR_EXPRESSION "daw_layout_check: OK")
add_test(NAME cli.lanes.layouts COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>"
         "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/lanes_layouts" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/lanes_layouts.cmake")
set_tests_properties(cli.lanes.layouts PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "lanes_layouts: OK")
# MG-3540: a song on the lanes of a layout, as one file and as a folder.
mg_test_program(mg_core_tests lane_export_check core_standalone/lane_export_check.cpp)
target_link_libraries(lane_export_check PRIVATE mg_core)
mg_apply_flags(lane_export_check)
add_test(NAME core.lane_export COMMAND mg_core_tests lane_export_check)
set_tests_properties(core.lane_export PROPERTIES PASS_REGULAR_EXPRESSION "lane_export_check: OK")
add_test(NAME cli.lanes.export COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>" "-DORACLE=$<TARGET_FILE:mg_oracle_smf>"
         "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/lanes_export" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/lanes_export.cmake")
set_tests_properties(cli.lanes.export PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "lanes_export: OK")
# MG-2117: what the score of a song lost, on the command line.
add_test(NAME cli.score_check COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/score_check"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/score_check.cmake")
set_tests_properties(cli.score_check PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "score_check: OK")
# MG-3541: note map, range and key switches of a lane.
mg_test_program(mg_core_tests lane_note_maps_check core_standalone/lane_note_maps_check.cpp)
target_link_libraries(lane_note_maps_check PRIVATE mg_core)
mg_apply_flags(lane_note_maps_check)
add_test(NAME core.lane_note_maps COMMAND mg_core_tests lane_note_maps_check)
set_tests_properties(core.lane_note_maps PROPERTIES PASS_REGULAR_EXPRESSION "lane_note_maps_check: OK")
# MG-3542: the songs of an album on one layout, and the layout an album keeps.
add_test(NAME cli.lanes.album COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>" "-DORACLE=$<TARGET_FILE:mg_oracle_smf>"
         "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/lanes_album" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/lanes_album.cmake")
set_tests_properties(cli.lanes.album PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "lanes_album: OK")
mg_test_program(mg_core_tests album_lane_layout_check core_standalone/album_lane_layout_check.cpp)
target_link_libraries(album_lane_layout_check PRIVATE mg_core)
mg_apply_flags(album_lane_layout_check)
add_test(NAME core.album_lane_layout COMMAND mg_core_tests album_lane_layout_check "${MG_FIXTURE_DIR}/album")
set_tests_properties(core.album_lane_layout PROPERTIES PASS_REGULAR_EXPRESSION "album_lane_layout_check: OK")
# MG-1387: two versions rendered for an A/B comparison, loudness matched or not.
mg_test_program(mg_core_tests render_ab_loudness_check core_standalone/render_ab_loudness_check.cpp)
target_link_libraries(render_ab_loudness_check PRIVATE mg_core)
mg_apply_flags(render_ab_loudness_check)
add_test(NAME cli.render.ab_loudness_match COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>"
         "-DTESTS=$<TARGET_FILE:mg_core_tests>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/render_ab_loudness"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/render_ab_loudness.cmake")
set_tests_properties(cli.render.ab_loudness_match PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "render_ab_loudness: OK")
# MG-1427: the loop audition command (the passes and the shift themselves: core.loop_region.lead_in_first_pass_and_transpose).
add_test(NAME cli.render.loop_audition COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>"
         "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/render_loop_audition" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/render_loop_audition.cmake")
set_tests_properties(cli.render.loop_audition PROPERTIES TIMEOUT 120
    PASS_REGULAR_EXPRESSION "render_loop_audition: OK")
# C++ oracles since MG-861: mg_oracle_smf (independent SMF reader and production oracle, its built-in reader
# self-test) and the CMake negative-control driver that tampers copies of the reference export (tests/oracles/fileformat).
add_test(NAME oracle.production_midi COMMAND mg_oracle_smf
         "${MG_PROD_WORK}/ref/piece" --project "${MG_PROD_WORK}/piece.mgproj" --lanes "${MG_PROD_FIX}/lanes_expression.json")
set_tests_properties(oracle.production_midi PROPERTIES FIXTURES_REQUIRED production_midi_pkg
    PASS_REGULAR_EXPRESSION "production ok: files=[0-9]+ notes=[0-9]+ keyswitches=[0-9]+ lane_events=[0-9]+ mismatches=0")
add_test(NAME oracle.production_midi_negative COMMAND ${CMAKE_COMMAND} "-DORACLE=$<TARGET_FILE:mg_oracle_smf>"
         "-DEXPORT=${MG_PROD_WORK}/ref/piece" "-DPROJECT=${MG_PROD_WORK}/piece.mgproj" "-DLANES=${MG_PROD_FIX}/lanes_expression.json"
         "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/production_oracle_negative"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/oracles/fileformat/ProductionNegative.cmake")
set_tests_properties(oracle.production_midi_negative PROPERTIES FIXTURES_REQUIRED production_midi_pkg
    PASS_REGULAR_EXPRESSION "production_oracle_negative: OK")
add_test(NAME oracle.smf_reader_selftest COMMAND mg_oracle_smf --self-test)
set_tests_properties(oracle.smf_reader_selftest PROPERTIES PASS_REGULAR_EXPRESSION "smf_reader_selftest: OK")

# MG-513: independent exact-fraction oracle for the tempo/meter reference fixture (with a mutation self-test); C++ since MG-861.
add_test(NAME oracle.tempo_map COMMAND mg_oracle_tempo_map "${MG_FIXTURE_DIR}/tempo_map/reference_v1.json" --self-test)
set_tests_properties(oracle.tempo_map PROPERTIES PASS_REGULAR_EXPRESSION "tempo_map_oracle: OK cases=5 probes=35 inverse=18")

# MG-1068 (the refactor plan F19-a): recipes interface, validation, CLI and MCP tools.
# core.recipes: planted single-defect table, built-in catalog compose (5 recipes x seeds 1/7/42) and stable ids.
mg_test_program(mg_core_tests recipes_check core_standalone/recipes_check.cpp)
target_link_libraries(recipes_check PRIVATE mg_core)
mg_apply_flags(recipes_check)
add_test(NAME core.recipes COMMAND mg_core_tests recipes_check)
set_tests_properties(core.recipes PROPERTIES PASS_REGULAR_EXPRESSION "recipes_check: OK" TIMEOUT 300)

# MG-1444: recipe descriptions state where they differ from the base preset; copied preset text and descriptions naming
# no difference are caught by the catalogue check. Written and compiled; run in the owner's final test run.
mg_test_program(mg_core_tests recipe_description_check core_standalone/recipe_description_check.cpp)
target_link_libraries(recipe_description_check PRIVATE mg_core)
mg_apply_flags(recipe_description_check)
add_test(NAME core.recipes.differs_from_preset_stated COMMAND mg_core_tests recipe_description_check)
set_tests_properties(core.recipes.differs_from_preset_stated PROPERTIES PASS_REGULAR_EXPRESSION "recipe_description_check: OK" TIMEOUT 300)

# MG-1536: the six ex_* expression strategies shape a given part without changing pitches or adding notes.
# Written and compiled; run in the owner's final test run.
mg_test_program(mg_core_tests expression_shaping_check core_standalone/expression_shaping_check.cpp)
target_link_libraries(expression_shaping_check PRIVATE mg_core)
mg_apply_flags(expression_shaping_check)
add_test(NAME backlog.cap_0180.ac02_expression_shapes_existing_notes COMMAND mg_core_tests expression_shaping_check)
set_tests_properties(backlog.cap_0180.ac02_expression_shapes_existing_notes PROPERTIES PASS_REGULAR_EXPRESSION "expression_shaping_check: OK" TIMEOUT 300)

# MG-1537: melody generation keeps fixed anchor notes and joins them inside the register with leaps of at most 7.
# Written and compiled; run in the owner's final test run.
mg_test_program(mg_core_tests melody_anchor_check core_standalone/melody_anchor_check.cpp)
target_link_libraries(melody_anchor_check PRIVATE mg_core)
mg_apply_flags(melody_anchor_check)
add_test(NAME backlog.cap_0180.ac03_melody_keeps_anchor_notes COMMAND mg_core_tests melody_anchor_check)
set_tests_properties(backlog.cap_0180.ac03_melody_keeps_anchor_notes PROPERTIES PASS_REGULAR_EXPRESSION "melody_anchor_check: OK" TIMEOUT 300)
# MG-2121: equal-cost melody routes settled by the documented tie-break; moving an anchor changes the phrase.
mg_test_program(mg_core_tests tie_break_route_check core_standalone/tie_break_route_check.cpp)
target_link_libraries(tie_break_route_check PRIVATE mg_core)
mg_apply_flags(tie_break_route_check)
add_test(NAME backlog.cap_0504.ac01_documented_tie_break_route COMMAND mg_core_tests tie_break_route_check)
set_tests_properties(backlog.cap_0504.ac01_documented_tie_break_route PROPERTIES PASS_REGULAR_EXPRESSION "tie_break_route_check: OK" TIMEOUT 300)
# MG-3787: the Zipf melody rhythm choice gives different onset-interval histograms.
mg_test_program(mg_core_tests zipf_rhythm_check core_standalone/zipf_rhythm_check.cpp)
target_link_libraries(zipf_rhythm_check PRIVATE mg_core)
mg_apply_flags(zipf_rhythm_check)
add_test(NAME backlog.cap_0504.ac03_zipf_melody_rhythm_choice COMMAND mg_core_tests zipf_rhythm_check)
set_tests_properties(backlog.cap_0504.ac03_zipf_melody_rhythm_choice PROPERTIES PASS_REGULAR_EXPRESSION "zipf_rhythm_check: OK" TIMEOUT 300)
# MG-3788: with exact_retrograde 1 the palindrome engine's second half is the exact retrograde of its first half.
mg_test_program(mg_core_tests palindrome_retrograde_check core_standalone/palindrome_retrograde_check.cpp)
target_link_libraries(palindrome_retrograde_check PRIVATE mg_core)
mg_apply_flags(palindrome_retrograde_check)
add_test(NAME backlog.cap_0504.ac04_exact_retrograde_palindrome COMMAND mg_core_tests palindrome_retrograde_check)
set_tests_properties(backlog.cap_0504.ac04_exact_retrograde_palindrome PROPERTIES PASS_REGULAR_EXPRESSION "palindrome_retrograde_check: OK" TIMEOUT 300)

# MG-1539: every built-in lead engine follows the chords in chord-following mode (strong beats on chord tones).
# Runs every lead engine three times; written and compiled; run in the owner's final test run.
mg_test_program(mg_core_tests lead_chord_follow_check core_standalone/lead_chord_follow_check.cpp)
target_link_libraries(lead_chord_follow_check PRIVATE mg_core)
mg_apply_flags(lead_chord_follow_check)
add_test(NAME backlog.cap_0180.ac05_every_lead_engine_follows_chords COMMAND mg_core_tests lead_chord_follow_check)
set_tests_properties(backlog.cap_0180.ac05_every_lead_engine_follows_chords PROPERTIES PASS_REGULAR_EXPRESSION "lead_chord_follow_check: OK" TIMEOUT 600)

# MG-1541: the backtracking cantus harmonisation reports the candidates it rejected and the rule each broke.
# Written and compiled; run in the owner's final test run.
mg_test_program(mg_core_tests cantus_trace_check core_standalone/cantus_trace_check.cpp)
target_link_libraries(cantus_trace_check PRIVATE mg_core)
mg_apply_flags(cantus_trace_check)
add_test(NAME backlog.cap_0180.ac07_cantus_backtracking_shows_rejects COMMAND mg_core_tests cantus_trace_check)
set_tests_properties(backlog.cap_0180.ac07_cantus_backtracking_shows_rejects PROPERTIES PASS_REGULAR_EXPRESSION "cantus_trace_check: OK" TIMEOUT 300)

# MG-1543 (MG-1538 merged): seed notes, verse theme reuse with re-fit, independent bass line.
# Written and compiled; run in the owner's final test run.
mg_test_program(mg_core_tests seed_note_check core_standalone/seed_note_check.cpp)
target_link_libraries(seed_note_check PRIVATE mg_core)
mg_apply_flags(seed_note_check)
add_test(NAME backlog.cap_0181.ac01_engine_seed_sensitivity_reported COMMAND mg_core_tests seed_note_check)
set_tests_properties(backlog.cap_0181.ac01_engine_seed_sensitivity_reported PROPERTIES PASS_REGULAR_EXPRESSION "seed_note_check: OK" TIMEOUT 900)
mg_test_program(mg_core_tests verse_theme_reuse_check core_standalone/verse_theme_reuse_check.cpp)
target_link_libraries(verse_theme_reuse_check PRIVATE mg_core)
mg_apply_flags(verse_theme_reuse_check)
add_test(NAME backlog.cap_0181.ac02_verse_theme_restated_and_refit COMMAND mg_core_tests verse_theme_reuse_check)
set_tests_properties(backlog.cap_0181.ac02_verse_theme_restated_and_refit PROPERTIES PASS_REGULAR_EXPRESSION "verse_theme_reuse_check: OK" TIMEOUT 300)
mg_test_program(mg_core_tests independent_bass_check core_standalone/independent_bass_check.cpp)
target_link_libraries(independent_bass_check PRIVATE mg_core)
mg_apply_flags(independent_bass_check)
add_test(NAME backlog.cap_0181.ac04_independent_bass_differs_in_pitch_only COMMAND mg_core_tests independent_bass_check)
set_tests_properties(backlog.cap_0181.ac04_independent_bass_differs_in_pitch_only PROPERTIES PASS_REGULAR_EXPRESSION "independent_bass_check: OK" TIMEOUT 300)

# MG-1544: pad and bass degeneracy guard (AC-2). Written and compiled; run in the owner's final test run.
mg_test_program(mg_core_tests pad_bass_guard_check core_standalone/pad_bass_guard_check.cpp)
target_link_libraries(pad_bass_guard_check PRIVATE mg_core)
mg_apply_flags(pad_bass_guard_check)
add_test(NAME backlog.cap_0182.ac02_pad_bass_degeneracy_guard COMMAND mg_core_tests pad_bass_guard_check)
set_tests_properties(backlog.cap_0182.ac02_pad_bass_degeneracy_guard PROPERTIES PASS_REGULAR_EXPRESSION "pad_bass_guard_check: OK" TIMEOUT 300)
# MG-1544 amendment 004: the guard on every route that makes notes (MGL, transactions, regenerate, parts, pipeline,
# recipe, song from source, a model's plan), stored with the song.
mg_test_program(mg_core_tests pad_bass_routes_check core_standalone/pad_bass_routes_check.cpp)
target_link_libraries(pad_bass_routes_check PRIVATE mg_core)
mg_apply_flags(pad_bass_routes_check)
add_test(NAME backlog.cap_0182.ac02_pad_bass_guard_on_every_route COMMAND mg_core_tests pad_bass_routes_check)
set_tests_properties(backlog.cap_0182.ac02_pad_bass_guard_on_every_route PROPERTIES PASS_REGULAR_EXPRESSION "pad_bass_routes_check: OK" TIMEOUT 300)
add_test(NAME cli.pad_bass_guard_routes COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis> -DENGINE=clave_son
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/pad_bass_guard_routes" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/pad_bass_guard_routes.cmake")
set_tests_properties(cli.pad_bass_guard_routes PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "pad_bass_guard_routes: OK")
# MG-1544 amendment 005: the guard is on for new songs only.
mg_test_program(mg_core_tests new_song_guard_check core_standalone/new_song_guard_check.cpp)
target_link_libraries(new_song_guard_check PRIVATE mg_core)
mg_apply_flags(new_song_guard_check)
add_test(NAME backlog.cap_0182.ac02_new_songs_guarded COMMAND mg_core_tests new_song_guard_check)
set_tests_properties(backlog.cap_0182.ac02_new_songs_guarded PROPERTIES PASS_REGULAR_EXPRESSION "new_song_guard_check: OK" TIMEOUT 300)
if(TARGET midigenesis_ws)
    add_test(NAME cli.pad_bass_guard_new_songs COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis> -DWS=$<TARGET_FILE:midigenesis_ws>
        "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/pad_bass_guard_new_songs" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/pad_bass_guard_new_songs.cmake")
    set_tests_properties(cli.pad_bass_guard_new_songs PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "pad_bass_guard_new_songs: OK")
endif()
# MG-1550 / MG-1493: drum rules 2 (no closed hat under an open hat; thinner pattern at low energy), opt-in. Written, not run.
mg_test_program(mg_core_tests drum_rules_check core_standalone/drum_rules_check.cpp)
target_link_libraries(drum_rules_check PRIVATE mg_core)
mg_apply_flags(drum_rules_check)
add_test(NAME backlog.cap_0186.ac01_techno_hihat_no_collision COMMAND mg_core_tests drum_rules_check collision)
add_test(NAME backlog.cap_0161.ac02_drum_density_below_half_energy COMMAND mg_core_tests drum_rules_check density)
set_tests_properties(backlog.cap_0186.ac01_techno_hihat_no_collision backlog.cap_0161.ac02_drum_density_below_half_energy
                     PROPERTIES PASS_REGULAR_EXPRESSION "drum_rules_check: OK" TIMEOUT 300)
# MG-2073: drums follow the bass (opt-in) and fills at section edges. Written, not run.
mg_test_program(mg_core_tests drums_follow_bass_check core_standalone/drums_follow_bass_check.cpp)
target_link_libraries(drums_follow_bass_check PRIVATE mg_core)
mg_apply_flags(drums_follow_bass_check)
add_test(NAME backlog.cap_0477c.ac01_drums_conditioned_on_bass_chords COMMAND mg_core_tests drums_follow_bass_check bass)
add_test(NAME backlog.cap_0477c.ac02_drum_fill_at_section_edges COMMAND mg_core_tests drums_follow_bass_check fill)
set_tests_properties(backlog.cap_0477c.ac01_drums_conditioned_on_bass_chords backlog.cap_0477c.ac02_drum_fill_at_section_edges
                     PROPERTIES PASS_REGULAR_EXPRESSION "drums_follow_bass_check: OK" TIMEOUT 300)
# MG-2071: trap hi-hat rolls before section changes, the lo-fi swing ratio pinned, the lo-fi late beat-2 snare (mg-2071-v1).
mg_test_program(mg_core_tests drum_idioms_check core_standalone/drum_idioms_check.cpp)
target_link_libraries(drum_idioms_check PRIVATE mg_core)
mg_apply_flags(drum_idioms_check)
add_test(NAME backlog.cap_0477a.ac01_trap_hihat_roll_at_transition COMMAND mg_core_tests drum_idioms_check ac1)
add_test(NAME backlog.cap_0477a.ac02_lofi_swing_ratio COMMAND mg_core_tests drum_idioms_check ac2)
add_test(NAME backlog.cap_0477a.ac03_lofi_late_beat2_snare COMMAND mg_core_tests drum_idioms_check ac3)
set_tests_properties(backlog.cap_0477a.ac01_trap_hihat_roll_at_transition PROPERTIES PASS_REGULAR_EXPRESSION "drum_idioms_check ac1: OK" TIMEOUT 300)
set_tests_properties(backlog.cap_0477a.ac02_lofi_swing_ratio PROPERTIES PASS_REGULAR_EXPRESSION "drum_idioms_check ac2: OK" TIMEOUT 300)
set_tests_properties(backlog.cap_0477a.ac03_lofi_late_beat2_snare PROPERTIES PASS_REGULAR_EXPRESSION "drum_idioms_check ac3: OK" TIMEOUT 300)
# MG-1463: final-chorus key lift (opt-in ComposeRequest::finalChorusLift).
mg_test_program(mg_core_tests final_chorus_lift_check core_standalone/final_chorus_lift_check.cpp)
target_link_libraries(final_chorus_lift_check PRIVATE mg_core)
mg_apply_flags(final_chorus_lift_check)
add_test(NAME core.arrangement.final_chorus_lift COMMAND mg_core_tests final_chorus_lift_check)
set_tests_properties(core.arrangement.final_chorus_lift PROPERTIES PASS_REGULAR_EXPRESSION "final_chorus_lift_check: OK" TIMEOUT 300)
# MG-1464: af_sonata realises the sonata sections (af::sonataFormNotes and the composeSong plan).
mg_test_program(mg_core_tests sonata_sections_check core_standalone/sonata_sections_check.cpp)
target_link_libraries(sonata_sections_check PRIVATE mg_core)
mg_apply_flags(sonata_sections_check)
add_test(NAME core.engine.sonata_sections COMMAND mg_core_tests sonata_sections_check)
set_tests_properties(core.engine.sonata_sections PROPERTIES PASS_REGULAR_EXPRESSION "sonata_sections_check: OK" TIMEOUT 300)

# MG-1545: engine control-response report, one section per acceptance item. Written and compiled; run in the owner's
# final test run.
mg_test_program(mg_core_tests control_response_check core_standalone/control_response_check.cpp)
target_link_libraries(control_response_check PRIVATE mg_core)
mg_apply_flags(control_response_check)
add_test(NAME backlog.cap_0183.ac01_mark_coupling_setting_giving_identic COMMAND mg_core_tests control_response_check ac1)
set_tests_properties(backlog.cap_0183.ac01_mark_coupling_setting_giving_identic PROPERTIES PASS_REGULAR_EXPRESSION "control_response_check: OK" TIMEOUT 300)
add_test(NAME backlog.cap_0183.ac02_mark_engine_restart_fixation_bars COMMAND mg_core_tests control_response_check ac2)
set_tests_properties(backlog.cap_0183.ac02_mark_engine_restart_fixation_bars PROPERTIES PASS_REGULAR_EXPRESSION "control_response_check: OK" TIMEOUT 300)
add_test(NAME backlog.cap_0183.ac03_show_declared_effect_control COMMAND mg_core_tests control_response_check ac3)
set_tests_properties(backlog.cap_0183.ac03_show_declared_effect_control PROPERTIES PASS_REGULAR_EXPRESSION "control_response_check: OK" TIMEOUT 300)
add_test(NAME backlog.cap_0183.ac04_show_hard_soft_rule_engine COMMAND mg_core_tests control_response_check ac4)
set_tests_properties(backlog.cap_0183.ac04_show_hard_soft_rule_engine PROPERTIES PASS_REGULAR_EXPRESSION "control_response_check: OK" TIMEOUT 300)
add_test(NAME backlog.cap_0183.ac05_show_lead_engine_chord_responsivenes COMMAND mg_core_tests control_response_check ac5)
set_tests_properties(backlog.cap_0183.ac05_show_lead_engine_chord_responsivenes PROPERTIES PASS_REGULAR_EXPRESSION "control_response_check: OK" TIMEOUT 300)
add_test(NAME backlog.cap_0183.ac06_show_named_bars_changed_engine_param COMMAND mg_core_tests control_response_check ac6)
set_tests_properties(backlog.cap_0183.ac06_show_named_bars_changed_engine_param PROPERTIES PASS_REGULAR_EXPRESSION "control_response_check: OK" TIMEOUT 300)
# MG-1069 (the refactor plan F19-b): recipe lifecycle rules (promotion, refusals, staleness, demotion, pairs, retirement).
mg_test_program(mg_core_tests recipe_lifecycle_check core_standalone/recipe_lifecycle_check.cpp)
target_link_libraries(recipe_lifecycle_check PRIVATE mg_core)
mg_apply_flags(recipe_lifecycle_check)
add_test(NAME core.recipe_lifecycle COMMAND mg_core_tests recipe_lifecycle_check)
set_tests_properties(core.recipe_lifecycle PROPERTIES PASS_REGULAR_EXPRESSION "recipe_lifecycle_check: OK" TIMEOUT 300)
# `recipes status` without a table: one `no decision` line per built-in recipe (read only); the table cases are in
# evidence.r8_kit_recipe_status.
add_test(NAME cli.recipes_status_none COMMAND midigenesis recipes status)
set_tests_properties(cli.recipes_status_none PROPERTIES PASS_REGULAR_EXPRESSION "^pop_first_sketch v1 no decision\nrock_first_sketch v1 no decision\nlofi_first_sketch v1 no decision\nrnb_first_sketch v1 no decision\ntrap_first_sketch v1 no decision\n$")
add_test(NAME cli.recipes_status COMMAND midigenesis recipes status --json)
set_tests_properties(cli.recipes_status PROPERTIES PASS_REGULAR_EXPRESSION "\"schema\": \"mg.recipe.status/1\"" FAIL_REGULAR_EXPRESSION "score")
# CLI: list, show, validate (catalog id and files), compose of every built-in recipe with the independent oracle on the
# written file (mg_oracle_recipe against hand-written expectations), refusals.
set(MG_RECIPE_WORK "${CMAKE_CURRENT_BINARY_DIR}/recipes")
file(MAKE_DIRECTORY "${MG_RECIPE_WORK}")
add_test(NAME cli.recipes_list COMMAND midigenesis recipes list)
set_tests_properties(cli.recipes_list PROPERTIES PASS_REGULAR_EXPRESSION "^pop_first_sketch\tv1\t[^\n]*\nrock_first_sketch\tv1\t[^\n]*\nlofi_first_sketch\tv1\t[^\n]*\nrnb_first_sketch\tv1\t[^\n]*\ntrap_first_sketch\tv1\t[^\n]*\n5 recipes")
add_test(NAME cli.recipes_list_json COMMAND midigenesis recipes list --json)
set_tests_properties(cli.recipes_list_json PROPERTIES PASS_REGULAR_EXPRESSION "\"schema\": \"mg.recipe.list/1\"")
add_test(NAME cli.recipes_show COMMAND midigenesis recipes show pop_first_sketch)
set_tests_properties(cli.recipes_show PROPERTIES PASS_REGULAR_EXPRESSION "tempo 100/112/120 key C major meter 4/4 form intro:4,verse:8,chorus:8,outro:4\n.*role lead strategy=motif_repetition instrument=synth_lead range=67..88")
# MG-5358: the key of the other built-in recipes by name; the JSON keeps the number.
add_test(NAME cli.recipes_show_key.rock COMMAND midigenesis recipes show rock_first_sketch)
set_tests_properties(cli.recipes_show_key.rock PROPERTIES PASS_REGULAR_EXPRESSION "\ntempo [^\n]* key E major meter ")
add_test(NAME cli.recipes_show_key.lofi COMMAND midigenesis recipes show lofi_first_sketch)
set_tests_properties(cli.recipes_show_key.lofi PROPERTIES PASS_REGULAR_EXPRESSION "\ntempo [^\n]* key F major meter ")
add_test(NAME cli.recipes_show_key.rnb COMMAND midigenesis recipes show rnb_first_sketch)
set_tests_properties(cli.recipes_show_key.rnb PROPERTIES PASS_REGULAR_EXPRESSION "\ntempo [^\n]* key Eb major meter ")
add_test(NAME cli.recipes_show_key.trap COMMAND midigenesis recipes show trap_first_sketch)
set_tests_properties(cli.recipes_show_key.trap PROPERTIES PASS_REGULAR_EXPRESSION "\ntempo [^\n]* key C# minor meter ")
add_test(NAME cli.recipes_show_json_key COMMAND midigenesis recipes show rnb_first_sketch --json)
set_tests_properties(cli.recipes_show_json_key PROPERTIES PASS_REGULAR_EXPRESSION "\"tonic\": 3[^0-9]")
add_test(NAME cli.recipes_validate_ok COMMAND midigenesis recipes validate pop_first_sketch)
set_tests_properties(cli.recipes_validate_ok PROPERTIES PASS_REGULAR_EXPRESSION "^valid pop_first_sketch v1\n$")
add_test(NAME cli.recipes_validate_file_ok COMMAND midigenesis recipes validate --file "${MG_FIXTURE_DIR}/recipes/custom_valid.json")
set_tests_properties(cli.recipes_validate_file_ok PROPERTIES PASS_REGULAR_EXPRESSION "^valid my_pop_sketch v2\n$")
add_test(NAME cli.recipes_validate_bad COMMAND midigenesis recipes validate --file "${MG_FIXTURE_DIR}/recipes/bad_pairing.json")
set_tests_properties(cli.recipes_validate_bad PROPERTIES PASS_REGULAR_EXPRESSION "\\[recipe\\.role_pairing\\] roles\\[1\\]\\.strategy: .*invalid: 1 findings")
add_test(NAME cli.recipes_validate_bad_exit COMMAND midigenesis recipes validate --file "${MG_FIXTURE_DIR}/recipes/bad_pairing.json")
set_tests_properties(cli.recipes_validate_bad_exit PROPERTIES WILL_FAIL TRUE)
add_test(NAME cli.recipes_validate_json COMMAND midigenesis recipes validate --file "${MG_FIXTURE_DIR}/recipes/bad_pairing.json" --json)
set_tests_properties(cli.recipes_validate_json PROPERTIES PASS_REGULAR_EXPRESSION "\"code\": \"recipe.role_pairing\"")
add_test(NAME cli.recipes_unknown_id COMMAND midigenesis recipes show Pop_first_sketch)
set_tests_properties(cli.recipes_unknown_id PROPERTIES PASS_REGULAR_EXPRESSION "\\[recipe\\.unknown\\]")
add_test(NAME cli.recipes_compose_bad_tempo COMMAND midigenesis recipes compose pop_first_sketch --tempo 150 --out "${MG_RECIPE_WORK}/never.mid")
set_tests_properties(cli.recipes_compose_bad_tempo PROPERTIES PASS_REGULAR_EXPRESSION "\\[recipe\\.tempo_range\\]")
add_test(NAME cli.recipes_compose_invalid COMMAND midigenesis recipes compose --file "${MG_FIXTURE_DIR}/recipes/bad_pairing.json" --out "${MG_RECIPE_WORK}/never.mid")
set_tests_properties(cli.recipes_compose_invalid PROPERTIES PASS_REGULAR_EXPRESSION "\\[recipe\\.role_pairing\\]")
add_test(NAME cli.recipes_usage COMMAND midigenesis recipes frobnicate)
set_tests_properties(cli.recipes_usage PROPERTIES PASS_REGULAR_EXPRESSION "unknown recipes subcommand 'frobnicate'")
add_test(NAME cli.recipes_compose_file COMMAND midigenesis recipes compose --file "${MG_FIXTURE_DIR}/recipes/custom_valid.json" --seed 3)
set_tests_properties(cli.recipes_compose_file PROPERTIES PASS_REGULAR_EXPRESSION "recipe my_pop_sketch v2 seed=3 tempo=108 bars=24 tracks=5")
foreach(_genre pop rock lofi rnb trap)
    set(_id "${_genre}_first_sketch")
    add_test(NAME cli.recipes_compose_${_genre} COMMAND midigenesis recipes compose ${_id} --seed 7
             --out "${MG_RECIPE_WORK}/${_id}.mid" --manifest "${MG_RECIPE_WORK}/${_id}.json")
    set_tests_properties(cli.recipes_compose_${_genre} PROPERTIES FIXTURES_SETUP mg_recipe_${_genre}
        PASS_REGULAR_EXPRESSION "recipe ${_id} v1 seed=7 [^\n]*\n.*wrote [^\n]*\nmanifest ")
    add_test(NAME cli.recipes_oracle_${_genre} COMMAND mg_oracle_recipe "${MG_RECIPE_WORK}/${_id}.mid"
             "${MG_FIXTURE_DIR}/recipes/first-sketch-expect.json" ${_id})
    # Passes on the oracle's exit status (0 ok, 1 mismatch, 2 usage), not on its output text (test honesty rule).
    set_tests_properties(cli.recipes_oracle_${_genre} PROPERTIES FIXTURES_REQUIRED mg_recipe_${_genre})
    # MG-1068 SC-001: the same independent check for the seeds 1 and 42 (15 songs in all).
    foreach(_seed 1 42)
        add_test(NAME cli.recipes_compose_${_genre}_seed${_seed} COMMAND midigenesis recipes compose ${_id} --seed ${_seed}
                 --out "${MG_RECIPE_WORK}/${_id}_${_seed}.mid" --manifest "${MG_RECIPE_WORK}/${_id}_${_seed}.json")
        set_tests_properties(cli.recipes_compose_${_genre}_seed${_seed} PROPERTIES FIXTURES_SETUP mg_recipe_${_genre}_${_seed}
            PASS_REGULAR_EXPRESSION "recipe ${_id} v1 seed=${_seed} [^\n]*\n.*wrote [^\n]*\nmanifest ")
        add_test(NAME cli.recipes_oracle_${_genre}_seed${_seed} COMMAND mg_oracle_recipe "${MG_RECIPE_WORK}/${_id}_${_seed}.mid"
                 "${MG_FIXTURE_DIR}/recipes/first-sketch-expect.json" ${_id})
        set_tests_properties(cli.recipes_oracle_${_genre}_seed${_seed} PROPERTIES FIXTURES_REQUIRED mg_recipe_${_genre}_${_seed})
    endforeach()
endforeach()
# mcp.recipe_tools: read-only MCP recipe tools (links mg_mcp).
mg_test_program(mg_core_tests recipe_tools_check core_standalone/recipe_tools_check.cpp)
target_link_libraries(recipe_tools_check PRIVATE mg_mcp)
mg_apply_flags(recipe_tools_check)
add_test(NAME mcp.recipe_tools COMMAND mg_core_tests recipe_tools_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(mcp.recipe_tools PROPERTIES PASS_REGULAR_EXPRESSION "recipe_tools_check: OK" TIMEOUT 300)
# MG-2072 (AC-4): a feel for each drum by its place in the bar. Qt-free. Written and compiled, not run.
mg_test_program(mg_core_tests drum_feel_check "${CMAKE_CURRENT_LIST_DIR}/drum_feel/drum_feel_check.cpp")
target_link_libraries(drum_feel_check PRIVATE mg_core)
mg_apply_flags(drum_feel_check)
add_test(NAME engines.drum_feel COMMAND mg_core_tests drum_feel_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(engines.drum_feel PROPERTIES PASS_REGULAR_EXPRESSION "drum_feel_check: OK" TIMEOUT 300)
# MG-1645: dotted beats in 6/8, 9/8 and 12/8. Written and compiled, not run.
mg_test_program(mg_core_tests compound_metre_check core_standalone/compound_metre_check.cpp)
target_link_libraries(compound_metre_check PRIVATE mg_core)
mg_apply_flags(compound_metre_check)
add_test(NAME generators.compound_metre_grouping COMMAND mg_core_tests compound_metre_check)
set_tests_properties(generators.compound_metre_grouping PROPERTIES PASS_REGULAR_EXPRESSION "compound_metre_check: OK" TIMEOUT 300)
# MG-3497: additive groupings by role, hat density, hats rewritten alone. Written, not run.
mg_test_program(mg_core_tests additive_groupings_check core_standalone/additive_groupings_check.cpp)
target_link_libraries(additive_groupings_check PRIVATE mg_core)
mg_apply_flags(additive_groupings_check)
add_test(NAME generators.additive_groupings_by_role COMMAND mg_core_tests additive_groupings_check roles)
add_test(NAME generators.additive_counts_from_notes COMMAND mg_core_tests additive_groupings_check counts)
add_test(NAME generators.additive_hats_rewrite_keeps_kicks COMMAND mg_core_tests additive_groupings_check hats)
set_tests_properties(generators.additive_groupings_by_role generators.additive_counts_from_notes generators.additive_hats_rewrite_keeps_kicks
                     PROPERTIES PASS_REGULAR_EXPRESSION "additive_groupings_check: OK" TIMEOUT 300)
# MG-1469: a chord track under a given melody. Written, not run.
mg_test_program(mg_core_tests harmonize_check core_standalone/harmonize_check.cpp)
target_link_libraries(harmonize_check PRIVATE mg_core)
mg_apply_flags(harmonize_check)
add_test(NAME core.harmony.harmonize_melody COMMAND mg_core_tests harmonize_check)
set_tests_properties(core.harmony.harmonize_melody PROPERTIES PASS_REGULAR_EXPRESSION "harmonize_check: OK" TIMEOUT 300)
# MG-3828: a melody whose key changes gets chords of the key that holds in each bar.
mg_test_program(mg_core_tests harmonize_key_change_check core_standalone/harmonize_key_change_check.cpp)
target_link_libraries(harmonize_key_change_check PRIVATE mg_core)
mg_apply_flags(harmonize_key_change_check)
add_test(NAME core.harmony.harmonize_key_change COMMAND mg_core_tests harmonize_key_change_check)
set_tests_properties(core.harmony.harmonize_key_change PROPERTIES PASS_REGULAR_EXPRESSION "harmonize_key_change_check: OK" TIMEOUT 300)
# MG-1535: an accompaniment for a played part follows its tempo map and harmony.
mg_test_program(mg_core_tests accompany_check core_standalone/accompany_check.cpp)
target_link_libraries(accompany_check PRIVATE mg_core)
mg_apply_flags(accompany_check)
add_test(NAME backlog.cap_0180.ac01_accompaniment_follows_played_tempo COMMAND mg_core_tests accompany_check)
set_tests_properties(backlog.cap_0180.ac01_accompaniment_follows_played_tempo PROPERTIES PASS_REGULAR_EXPRESSION "accompany_check: OK" TIMEOUT 300)
# MG-3849: the accompaniment of a played part follows the song's key changes; one key stays byte-identical.
mg_test_program(mg_core_tests accompany_key_change_check core_standalone/accompany_key_change_check.cpp)
target_link_libraries(accompany_key_change_check PRIVATE mg_core)
mg_apply_flags(accompany_key_change_check)
add_test(NAME core.harmony.accompany_key_change COMMAND mg_core_tests accompany_key_change_check)
set_tests_properties(core.harmony.accompany_key_change PROPERTIES PASS_REGULAR_EXPRESSION "accompany_key_change_check: OK" TIMEOUT 300)
# MG-3846: the stored song request keeps chord snap, section tension and end tempo; old requests read as before.
mg_test_program(mg_core_tests request_fields_check core_standalone/request_fields_check.cpp)
target_link_libraries(request_fields_check PRIVATE mg_core)
mg_apply_flags(request_fields_check)
add_test(NAME core.export.request_keeps_fields COMMAND mg_core_tests request_fields_check)
set_tests_properties(core.export.request_keeps_fields PROPERTIES PASS_REGULAR_EXPRESSION "request_fields_check: OK" TIMEOUT 300)
# MG-3848: evaluate.gate accepts a candidate on a draft branch of the bound song; promotion stays with the person.
mg_test_program(mg_core_tests mcp_gate_draft_branch_check core_standalone/mcp_gate_draft_branch_check.cpp)
target_link_libraries(mcp_gate_draft_branch_check PRIVATE mg_core)
mg_apply_flags(mcp_gate_draft_branch_check)
add_test(NAME mcp.gate_draft_branch COMMAND mg_core_tests mcp_gate_draft_branch_check)
set_tests_properties(mcp.gate_draft_branch PROPERTIES PASS_REGULAR_EXPRESSION "mcp_gate_draft_branch_check: OK" TIMEOUT 300)
# MG-2239 AC-1: an impossible constrained-melody request names its minimal conflict set (QuickXplain).
mg_test_program(mg_core_tests melody_conflict_check core_standalone/melody_conflict_check.cpp)
target_link_libraries(melody_conflict_check PRIVATE mg_core)
mg_apply_flags(melody_conflict_check)
add_test(NAME backlog.cap_0598.ac01_minimal_conflict_set COMMAND mg_core_tests melody_conflict_check)
set_tests_properties(backlog.cap_0598.ac01_minimal_conflict_set PROPERTIES PASS_REGULAR_EXPRESSION "melody_conflict_check: OK" TIMEOUT 300)
# MG-2128: the engine rule report (labelled rules, per-rule violation counts and rates per render).
mg_test_program(mg_core_tests engine_rules_check core_standalone/engine_rules_check.cpp)
target_link_libraries(engine_rules_check PRIVATE mg_core)
mg_apply_flags(engine_rules_check)
add_test(NAME backlog.cap_0509b.ac01_rule_labels_and_violation_rates COMMAND mg_core_tests engine_rules_check)
set_tests_properties(backlog.cap_0509b.ac01_rule_labels_and_violation_rates PROPERTIES PASS_REGULAR_EXPRESSION "engine_rules_check: OK" TIMEOUT 600)
# MG-1473: restyle selected bars keeping motif relations. Written, not run.
mg_test_program(mg_core_tests restyle_check core_standalone/restyle_check.cpp)
target_link_libraries(restyle_check PRIVATE mg_core)
mg_apply_flags(restyle_check)
add_test(NAME core.melody.restyle_bars_keeps_relations COMMAND mg_core_tests restyle_check)
set_tests_properties(core.melody.restyle_bars_keeps_relations PROPERTIES PASS_REGULAR_EXPRESSION "restyle_check: OK" TIMEOUT 300)
# MG-1477: the harmonicity dial of chord_tone_weighted.
mg_test_program(mg_core_tests harmonicity_dial_check core_standalone/harmonicity_dial_check.cpp)
target_link_libraries(harmonicity_dial_check PRIVATE mg_core)
mg_apply_flags(harmonicity_dial_check)
add_test(NAME core.melody.harmonicity_dial COMMAND mg_core_tests harmonicity_dial_check)
set_tests_properties(core.melody.harmonicity_dial PROPERTIES PASS_REGULAR_EXPRESSION "harmonicity_dial_check: OK" TIMEOUT 300)
# MG-2037: the half-cadence note follows the bar's chord (opt-in). Written, not run.
mg_test_program(mg_core_tests half_cadence_chord_check core_standalone/half_cadence_chord_check.cpp)
target_link_libraries(half_cadence_chord_check PRIVATE mg_core)
mg_apply_flags(half_cadence_chord_check)
add_test(NAME backlog.cap_0455.ac01_choose_half_cadence_note_bar_chord COMMAND mg_core_tests half_cadence_chord_check)
set_tests_properties(backlog.cap_0455.ac01_choose_half_cadence_note_bar_chord PROPERTIES PASS_REGULAR_EXPRESSION "half_cadence_chord_check: OK" TIMEOUT 300)

# MG-3575: Ctrl+R and an extension make proposals that change only the exact selection (written, not run: BUILD-1000).
mg_test_program(mg_core_tests selection_scope_core_check core_standalone/selection_scope_check.cpp)
target_link_libraries(selection_scope_core_check PRIVATE mg_core)
mg_apply_flags(selection_scope_core_check)
add_test(NAME core.selection_scope COMMAND mg_core_tests selection_scope_core_check)
set_tests_properties(core.selection_scope PROPERTIES PASS_REGULAR_EXPRESSION "selection_scope_check: OK" TIMEOUT 300)
# MG-3577: generate-class tools only stage candidates and host controls stay closed to AI roles (tools); a shared theme is
# cloned for one cell so a motif edit stays in that cell (theme). Qt-free program over mg_mcp.
mg_test_program(mg_core_tests protect_writes_core_check core_standalone/protect_writes_check.cpp)
target_link_libraries(protect_writes_core_check PRIVATE mg_mcp)
mg_apply_flags(protect_writes_core_check)
add_test(NAME core.protect_writes_tools COMMAND mg_core_tests protect_writes_core_check tools)
set_tests_properties(core.protect_writes_tools PROPERTIES PASS_REGULAR_EXPRESSION "protect_writes_check: OK" TIMEOUT 300)
add_test(NAME core.protect_writes_theme COMMAND mg_core_tests protect_writes_core_check theme)
set_tests_properties(core.protect_writes_theme PROPERTIES PASS_REGULAR_EXPRESSION "protect_writes_check: OK" TIMEOUT 300)
# MG-3578: candidate records (keep, edit, discard by hash; approve once, one approved child, stale and altered refused;
# exact undo).
mg_test_program(mg_core_tests candidate_record_core_check core_standalone/candidate_record_check.cpp)
target_link_libraries(candidate_record_core_check PRIVATE mg_core)
mg_apply_flags(candidate_record_core_check)
add_test(NAME core.candidate_records COMMAND mg_core_tests candidate_record_core_check)
set_tests_properties(core.candidate_records PROPERTIES PASS_REGULAR_EXPRESSION "candidate_record_check: OK" TIMEOUT 300)
# MG-3579: one named case per protected-write refusal (direct writes, stale variants, altered hashes, shared motifs,
# crossing notes, CC and bend leaks, disconnect, autonomous resume).
mg_test_program(mg_core_tests protect_writes_refusal_core_check core_standalone/protect_writes_refusal_check.cpp)
target_link_libraries(protect_writes_refusal_core_check PRIVATE mg_mcp)
mg_apply_flags(protect_writes_refusal_core_check)
add_test(NAME core.protect_writes_refusals COMMAND mg_core_tests protect_writes_refusal_core_check)
set_tests_properties(core.protect_writes_refusals PROPERTIES PASS_REGULAR_EXPRESSION "protect_writes_refusal_check: OK" TIMEOUT 300)

# MG-2135 (CAP-0511 AC-3): a new song starts with zero notes and only its brief's structure; its hash matches the
# recorded empty-start hash; planted prior-song notes, chords and another brief's structure are refused.
mg_test_program(mg_core_tests song_start_core_check core_standalone/song_start_check.cpp)
target_link_libraries(song_start_core_check PRIVATE mg_core)
mg_apply_flags(song_start_core_check)
add_test(NAME backlog.cap_0511b.ac01_empty_song_start_state COMMAND mg_core_tests song_start_core_check
         ${PROJECT_SOURCE_DIR}/tests/fixtures/song_start/empty-start.json)
set_tests_properties(backlog.cap_0511b.ac01_empty_song_start_state PROPERTIES PASS_REGULAR_EXPRESSION "song_start_check: OK" TIMEOUT 300)

# MG-1474: the song-level theme stream of MGL compile and its phrase-structure report.
mg_test_program(mg_core_tests song_theme_stream_check core_standalone/song_theme_stream_check.cpp)
target_link_libraries(song_theme_stream_check PRIVATE mg_core)
mg_apply_flags(song_theme_stream_check)
add_test(NAME mgl.compile.song_level_theme_stream COMMAND mg_core_tests song_theme_stream_check)
set_tests_properties(mgl.compile.song_level_theme_stream PROPERTIES PASS_REGULAR_EXPRESSION "song_theme_stream_check: OK" TIMEOUT 300)

# MG-1476: set a stress-marked lyric onto an existing melody.
mg_test_program(mg_core_tests lyric_setting_check core_standalone/lyric_setting_check.cpp)
target_link_libraries(lyric_setting_check PRIVATE mg_core)
mg_apply_flags(lyric_setting_check)
add_test(NAME core.melody.lyrics_stress_alignment COMMAND mg_core_tests lyric_setting_check)
set_tests_properties(core.melody.lyrics_stress_alignment PROPERTIES PASS_REGULAR_EXPRESSION "lyric_setting_check: OK" TIMEOUT 300)
# MG-2288 (extends MG-037): each motif under the baseline and the project order-1 Markov model; planted songs, offline.
mg_test_program(mg_core_tests mg2288_markov_compare_check core_standalone/mg2288_markov_compare_check.cpp)
target_link_libraries(mg2288_markov_compare_check PRIVATE mg_core)
mg_apply_flags(mg2288_markov_compare_check)
add_test(NAME backlog.r8_015.ac01 COMMAND mg_core_tests mg2288_markov_compare_check)
set_tests_properties(backlog.r8_015.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2288_markov_compare_check: OK" TIMEOUT 300)

# MG-2304 AC-2: a motif that follows a progression moved up a fourth keeps melody.motif_recurrence; AC-3 (bundle call):
# the screen's track restriction as the bundle calls it.
mg_test_program(mg_core_tests mg2304_motif_transpose_check core_standalone/mg2304_motif_transpose_check.cpp)
target_link_libraries(mg2304_motif_transpose_check PRIVATE mg_core)
mg_apply_flags(mg2304_motif_transpose_check)
add_test(NAME backlog.r8_031.ac02 COMMAND mg_core_tests mg2304_motif_transpose_check)
set_tests_properties(backlog.r8_031.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "mg2304_motif_transpose_check: OK" TIMEOUT 300)
mg_test_program(mg_core_tests mg2304_screen_restrict_check core_standalone/mg2304_screen_restrict_check.cpp)
target_link_libraries(mg2304_screen_restrict_check PRIVATE mg_core)
mg_apply_flags(mg2304_screen_restrict_check)
add_test(NAME backlog.r8_031.ac03_bundle COMMAND mg_core_tests mg2304_screen_restrict_check)
set_tests_properties(backlog.r8_031.ac03_bundle PROPERTIES PASS_REGULAR_EXPRESSION "mg2304_screen_restrict_check: OK" TIMEOUT 300)

# MG-2417 AC-2: the screen report records its reference set with an order-independent digest.
mg_test_program(mg_core_tests mg2417_reference_set_check core_standalone/mg2417_reference_set_check.cpp)
target_link_libraries(mg2417_reference_set_check PRIVATE mg_core)
mg_apply_flags(mg2417_reference_set_check)
add_test(NAME backlog.r8_144.ac02 COMMAND mg_core_tests mg2417_reference_set_check)
set_tests_properties(backlog.r8_144.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "mg2417_reference_set_check: OK" TIMEOUT 300)

# MG-1480: theme search across transforms (inversion) and roles.
mg_test_program(mg_core_tests theme_search_check core_standalone/theme_search_check.cpp)
target_link_libraries(theme_search_check PRIVATE mg_core)
mg_apply_flags(theme_search_check)
add_test(NAME core.theme_search.transforms_and_roles COMMAND mg_core_tests theme_search_check)
set_tests_properties(core.theme_search.transforms_and_roles PROPERTIES PASS_REGULAR_EXPRESSION "theme_search_check: OK" TIMEOUT 300)
# MG-3046: the motif report finds the transposed, inverted and rhythm-altered returns among six look-alike distractors;
# its oracle rejects three planted runs.
mg_test_program(mg_core_tests theme_search_distractors_check core_standalone/theme_search_distractors_check.cpp)
target_link_libraries(theme_search_distractors_check PRIVATE mg_core)
mg_apply_flags(theme_search_distractors_check)
add_test(NAME core.theme_search.returns_and_distractors COMMAND mg_core_tests theme_search_distractors_check)
set_tests_properties(core.theme_search.returns_and_distractors PROPERTIES PASS_REGULAR_EXPRESSION "theme_search_distractors_check: OK" TIMEOUT 300)
# MG-3845: theme search report version 2 needs longer fragments; version 1 unchanged.
mg_test_program(mg_core_tests theme_fragment_minimum_check core_standalone/theme_fragment_minimum_check.cpp)
target_link_libraries(theme_fragment_minimum_check PRIVATE mg_core)
mg_apply_flags(theme_fragment_minimum_check)
add_test(NAME core.mg3845_theme_fragment_minimum COMMAND mg_core_tests theme_fragment_minimum_check)
set_tests_properties(core.mg3845_theme_fragment_minimum PROPERTIES PASS_REGULAR_EXPRESSION "mg3845_theme_fragment_minimum_check: OK" TIMEOUT 300)
# MG-1498: phase step length of the phasing process (step_bars): the upper voice moves one slot per step; the setting
# survives save and reopen.
mg_test_program(mg_core_tests phase_step_check core_standalone/phase_step_check.cpp)
target_link_libraries(phase_step_check PRIVATE mg_core)
mg_apply_flags(phase_step_check)
add_test(NAME backlog.cap_0162.ac04_phase_step_length_setting COMMAND mg_core_tests phase_step_check)
set_tests_properties(backlog.cap_0162.ac04_phase_step_length_setting PROPERTIES PASS_REGULAR_EXPRESSION "phase_step_check: OK" TIMEOUT 300)
# MG-2024: sections sharing a label share material by construction (opt-in ComposeRequest::shareLabelMaterial).
mg_test_program(mg_core_tests label_material_check core_standalone/label_material_check.cpp)
target_link_libraries(label_material_check PRIVATE mg_core)
mg_apply_flags(label_material_check)
add_test(NAME generators.label_material_reuse COMMAND mg_core_tests label_material_check)
set_tests_properties(generators.label_material_reuse PROPERTIES PASS_REGULAR_EXPRESSION "label_material_check: OK" TIMEOUT 300)
# MG-3487: an arpeggio step without a chord plays the third of the key's scale; sound rules 1 keep the earlier notes.
mg_test_program(mg_core_tests arp_minor_third_check core_standalone/arp_minor_third_check.cpp)
target_link_libraries(arp_minor_third_check PRIVATE mg_core)
mg_apply_flags(arp_minor_third_check)
add_test(NAME backlog.mg_3487.ac01_arpeggio_minor_third COMMAND mg_core_tests arp_minor_third_check)
set_tests_properties(backlog.mg_3487.ac01_arpeggio_minor_third PROPERTIES PASS_REGULAR_EXPRESSION "arp_minor_third_check: OK" TIMEOUT 300)
# MG-2796: the repeats of a theme that does not fit the harmony loop follow the chords (sound rules 2).
mg_test_program(mg_core_tests theme_repeat_check core_standalone/theme_repeat_check.cpp)
target_link_libraries(theme_repeat_check PRIVATE mg_core)
mg_apply_flags(theme_repeat_check)
add_test(NAME backlog.r8_523.ac01 COMMAND mg_core_tests theme_repeat_check)
set_tests_properties(backlog.r8_523.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "theme_repeat_check: OK" TIMEOUT 300)
# MG-2714: engines are told where sections and phrases end (ac02), and their notes respond to it (ac03).
mg_test_program(mg_core_tests position_response_check core_standalone/position_response_check.cpp)
target_link_libraries(position_response_check PRIVATE mg_core)
mg_apply_flags(position_response_check)
add_test(NAME backlog.r8_441.ac02 COMMAND mg_core_tests position_response_check told)
set_tests_properties(backlog.r8_441.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "position_response_check told: OK" TIMEOUT 300)
add_test(NAME backlog.r8_441.ac03 COMMAND mg_core_tests position_response_check response)
set_tests_properties(backlog.r8_441.ac03 PROPERTIES PASS_REGULAR_EXPRESSION "position_response_check response: OK" TIMEOUT 300)
# MG-4153: the phrase-end check reads the engine itself, on the input the compiler hands it (direct, planted: rule switched
# off, ignoring: an engine that ignores the ends is reported while its compiled notes still close; half: G and D targets,
# a planted tonic engine reported; lastbar: the lengthening is needed, its deletion caught).
mg_test_program(mg_core_tests phrase_end_engine_check core_standalone/phrase_end_engine_check.cpp)
target_link_libraries(phrase_end_engine_check PRIVATE mg_core)
mg_apply_flags(phrase_end_engine_check)
foreach(_mg4153_case IN ITEMS direct planted ignoring half lastbar)
    add_test(NAME core.mg4153_phrase_end_engine.${_mg4153_case} COMMAND mg_core_tests phrase_end_engine_check ${_mg4153_case})
    set_tests_properties(core.mg4153_phrase_end_engine.${_mg4153_case} PROPERTIES
        PASS_REGULAR_EXPRESSION "phrase_end_engine_check ${_mg4153_case}: OK" TIMEOUT 600)
endforeach()
# MG-1546: brass, guitar and winds name strategies of their own (six new catalog strategies, family profiles).
mg_test_program(mg_core_tests family_strategies_check core_standalone/family_strategies_check.cpp)
target_link_libraries(family_strategies_check PRIVATE mg_core)
mg_apply_flags(family_strategies_check)
add_test(NAME backlog.cap_0184.ac01_family_specific_strategies COMMAND mg_core_tests family_strategies_check)
set_tests_properties(backlog.cap_0184.ac01_family_specific_strategies PROPERTIES PASS_REGULAR_EXPRESSION "family_strategies_check: OK" TIMEOUT 300)

# MG-2384 (extends MG-223): masking, inversion, retrograde (ac02) and plain words for the melodic builders (ac01).
mg_test_program(mg_core_tests mg2384_motif_aliases core_standalone/mg2384_motif_aliases.cpp)
target_link_libraries(mg2384_motif_aliases PRIVATE mg_core)
mg_apply_flags(mg2384_motif_aliases)
add_test(NAME backlog.r8_111.ac01 COMMAND mg_core_tests mg2384_motif_aliases ac01)
set_tests_properties(backlog.r8_111.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2384_motif_aliases ac01: OK" TIMEOUT 300)
add_test(NAME backlog.r8_111.ac02 COMMAND mg_core_tests mg2384_motif_aliases ac02)
set_tests_properties(backlog.r8_111.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "mg2384_motif_aliases ac02: OK" TIMEOUT 300)
# MG-4140: key pressure follows the lane's note map.
mg_test_program(mg_core_tests lane_pressure_check core_standalone/lane_pressure_check.cpp)
target_link_libraries(lane_pressure_check PRIVATE mg_core)
mg_apply_flags(lane_pressure_check)
add_test(NAME core.lane_pressure_follows_map COMMAND mg_core_tests lane_pressure_check)
set_tests_properties(core.lane_pressure_follows_map PROPERTIES PASS_REGULAR_EXPRESSION "lane_pressure_check: OK")
