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
# C++ oracle since MG-861 (R6-286): mg_oracle_visual feed (tests/oracles/fileformat).
add_test(NAME oracle.visual_feed_alignment COMMAND mg_oracle_visual feed "${MG_FEED_WORK}/pkg")
set_tests_properties(oracle.visual_feed_alignment PROPERTIES FIXTURES_REQUIRED visual_feed_pkg
    PASS_REGULAR_EXPRESSION "alignment ok: frames=[0-9]+ section_cues=[0-9]+ beat_cues=[0-9]+ mismatches=0")

# MG-295: production MIDI export (Qt-free, every preset). Reference export via the CLI, checked by an independent
# standard-library SMF reader written from the SMF 1.0 structure (not the product reader). The real DAW import is
# human-only (docs/lab/reference/production/daw-import-checklist.md) and never a CTest result.
set(MG_PROD_FIX "${MG_FIXTURE_DIR}/production")
set(MG_PROD_WORK "${CMAKE_CURRENT_BINARY_DIR}/production_midi")
mg_test_program(mg_core_tests production_midi_check core_standalone/production_midi_check.cpp)
target_link_libraries(production_midi_check PRIVATE mg_core)
mg_apply_flags(production_midi_check)
add_test(NAME core.production_midi COMMAND mg_core_tests production_midi_check)
set_tests_properties(core.production_midi PROPERTIES PASS_REGULAR_EXPRESSION "production_midi_check: OK" RUN_SERIAL TRUE)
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
add_test(NAME cli.midi_export COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>" "-DWORK=${MG_PROD_WORK}"
         "-DLANES=${MG_PROD_FIX}/lanes_expression.json" "-DMAP=${MG_PROD_FIX}/artmap_valid.json"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/midi_export_test.cmake")
set_tests_properties(cli.midi_export PROPERTIES FIXTURES_SETUP production_midi_pkg
    PASS_REGULAR_EXPRESSION "midi-export .* stems=[0-9]+ excluded=[0-9]+ keyswitches=[0-9]+ lane_events=[0-9]+ song_sha256=[0-9a-f]+")
add_test(NAME cli.midi_export_usage COMMAND midigenesis midi-export)
set_tests_properties(cli.midi_export_usage PROPERTIES WILL_FAIL TRUE)
add_test(NAME cli.midi_export_missing_input COMMAND midigenesis midi-export "${CMAKE_CURRENT_BINARY_DIR}/no-such-piece.mgproj" --dir "${CMAKE_CURRENT_BINARY_DIR}")
set_tests_properties(cli.midi_export_missing_input PROPERTIES WILL_FAIL TRUE)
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
# C++ oracles since MG-861 (R6-286): mg_oracle_smf (independent SMF reader and production oracle, its built-in reader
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
