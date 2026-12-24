# Per-area test list: playback (MG-652, RP-167 P4). Included by tests/CMakeLists.txt with include(), so
# CMAKE_CURRENT_SOURCE_DIR is tests/ and CMAKE_CURRENT_BINARY_DIR is the tests build directory. Moved verbatim
# from tests/CMakeLists.txt; register new tests of this area here.

# MG-513: Qt-free exact time and musical position check, every preset.
mg_test_program(mg_core_tests tempo_position_core_check core_standalone/tempo_position_check.cpp)
target_link_libraries(tempo_position_core_check PRIVATE mg_core)
mg_apply_flags(tempo_position_core_check)
add_test(NAME core.tempo_position_standalone COMMAND mg_core_tests tempo_position_core_check)
set_tests_properties(core.tempo_position_standalone PROPERTIES PASS_REGULAR_EXPRESSION "tempo_position_check: OK")

# MG-514: Qt-free instrument source decision check, every preset.
mg_test_program(mg_core_tests instrument_source_core_check core_standalone/instrument_source_check.cpp)
target_link_libraries(instrument_source_core_check PRIVATE mg_core)
mg_apply_flags(instrument_source_core_check)
add_test(NAME core.instrument_source_standalone COMMAND mg_core_tests instrument_source_core_check)
set_tests_properties(core.instrument_source_standalone PROPERTIES PASS_REGULAR_EXPRESSION "instrument_source_check: OK")

# MG-515: Qt-free instrument browser check (GM catalogue, search, one-note audition, set rules), every preset.
mg_test_program(mg_core_tests instrument_browser_core_check core_standalone/instrument_browser_check.cpp)
target_link_libraries(instrument_browser_core_check PRIVATE mg_core)
mg_apply_flags(instrument_browser_core_check)
add_test(NAME core.instrument_browser_standalone COMMAND mg_core_tests instrument_browser_core_check)
set_tests_properties(core.instrument_browser_standalone PROPERTIES PASS_REGULAR_EXPRESSION "instrument_browser_check: OK")

# MG-516: Qt-free track mixer check (solo/mute rule, CC7/CC10 song values, preview-only mix), every preset.
mg_test_program(mg_core_tests mixer_core_check core_standalone/mixer_check.cpp)
target_link_libraries(mixer_core_check PRIVATE mg_core)
mg_apply_flags(mixer_core_check)
add_test(NAME core.mixer_standalone COMMAND mg_core_tests mixer_core_check)
set_tests_properties(core.mixer_standalone PROPERTIES PASS_REGULAR_EXPRESSION "mixer_check: OK")
# MG-517: Qt-free per-track meter check (observed stem levels, inactive tracks, logical label), every preset.
mg_test_program(mg_core_tests meters_core_check core_standalone/meters_check.cpp)
target_link_libraries(meters_core_check PRIVATE mg_core)
mg_apply_flags(meters_core_check)
add_test(NAME core.meters_standalone COMMAND mg_core_tests meters_core_check)
set_tests_properties(core.meters_standalone PROPERTIES PASS_REGULAR_EXPRESSION "meters_check: OK")
# MG-518: Qt-free render cache check (content keys, hit/miss, invalidation), every preset.
mg_test_program(mg_core_tests render_cache_core_check core_standalone/render_cache_check.cpp)
target_link_libraries(render_cache_core_check PRIVATE mg_core)
mg_apply_flags(render_cache_core_check)
add_test(NAME core.render_cache_standalone COMMAND mg_core_tests render_cache_core_check)
set_tests_properties(core.render_cache_standalone PROPERTIES PASS_REGULAR_EXPRESSION "render_cache_check: OK")
# MG-521: Qt-free MIDI short-message codec check (decode/pack round trip, system messages dropped), every preset.
mg_test_program(mg_core_tests midi_live_core_check core_standalone/midi_live_check.cpp)
target_link_libraries(midi_live_core_check PRIVATE mg_core)
mg_apply_flags(midi_live_core_check)
add_test(NAME core.midi_live_standalone COMMAND mg_core_tests midi_live_core_check)
set_tests_properties(core.midi_live_standalone PROPERTIES PASS_REGULAR_EXPRESSION "midi_live_check: OK")
# MG-522: Qt-free MIDI recording check (capture, tempo-map placement, quantize preview oracle, additive lock-checked take).
mg_test_program(mg_core_tests midi_recording_core_check core_standalone/midi_recording_check.cpp)
target_link_libraries(midi_recording_core_check PRIVATE mg_core)
mg_apply_flags(midi_recording_core_check)
add_test(NAME core.midi_recording_standalone COMMAND mg_core_tests midi_recording_core_check)
set_tests_properties(core.midi_recording_standalone PROPERTIES PASS_REGULAR_EXPRESSION "midi_recording_check: OK")
# MG-1636 (CAP-0229 AC1): overdub latency offset and overdub or replace kept as one change (Qt-free).
mg_test_program(mg_core_tests overdub_latency_check core_standalone/overdub_latency_check.cpp)
target_link_libraries(overdub_latency_check PRIVATE mg_core)
mg_apply_flags(overdub_latency_check)
add_test(NAME backlog.cap_0229.ac01_overdub_latency_compensated COMMAND mg_core_tests overdub_latency_check)
set_tests_properties(backlog.cap_0229.ac01_overdub_latency_compensated PROPERTIES PASS_REGULAR_EXPRESSION "overdub_latency_check: OK" TIMEOUT 300)
# MG-523: Qt-free external MIDI output schedule and safe reset check, every preset.
mg_test_program(mg_core_tests midi_output_core_check core_standalone/midi_output_check.cpp)
target_link_libraries(midi_output_core_check PRIVATE mg_core)
mg_apply_flags(midi_output_core_check)
add_test(NAME core.midi_output_standalone COMMAND mg_core_tests midi_output_core_check)
set_tests_properties(core.midi_output_standalone PROPERTIES PASS_REGULAR_EXPRESSION "midi_output_check: OK")
# MG-524: Qt-free export assistant check (plan, byte identity with MG-295, explicit overwrite, staging clean-up), every preset.
mg_test_program(mg_core_tests export_assistant_core_check core_standalone/export_assistant_check.cpp)
target_link_libraries(export_assistant_core_check PRIVATE mg_core)
mg_apply_flags(export_assistant_core_check)
add_test(NAME core.export_assistant_standalone COMMAND mg_core_tests export_assistant_core_check)
set_tests_properties(core.export_assistant_standalone PROPERTIES PASS_REGULAR_EXPRESSION "export_assistant_check: OK")
# MG-519: Qt-free streaming check (chunked worker stream equals the whole render), every preset.
mg_test_program(mg_core_tests streaming_core_check core_standalone/streaming_check.cpp)
target_link_libraries(streaming_core_check PRIVATE mg_core)
mg_apply_flags(streaming_core_check)
add_test(NAME core.streaming_standalone COMMAND mg_core_tests streaming_core_check)
set_tests_properties(core.streaming_standalone PROPERTIES PASS_REGULAR_EXPRESSION "streaming_check: OK")
# MG-526: audio integration gate, Qt-free part (tempo-map oracle, actual render fingerprints, transport rules,
# streaming, guided export, MIDI schedule and safe reset), every preset including core-only. Writes a temp folder.
mg_test_program(mg_core_tests audio_integration_check core_standalone/audio_integration_check.cpp)
target_link_libraries(audio_integration_check PRIVATE mg_core)
mg_apply_flags(audio_integration_check)
add_test(NAME core.audio_integration COMMAND mg_core_tests audio_integration_check)
set_tests_properties(core.audio_integration PROPERTIES PASS_REGULAR_EXPRESSION "audio_integration_check: OK" TIMEOUT 300)

add_test(NAME cli.version COMMAND midigenesis --version)
set_tests_properties(cli.version PROPERTIES PASS_REGULAR_EXPRESSION "midigenesis ${PROJECT_VERSION}")
# MG-1201 amendment 002 (build engineer): the qt field of --version --json equals this tree's MIDIGENESIS_BUILD_QT (false on
# the Qt-free core tree, true on the full tree). The core. prefix runs it in the gate's narrowed core step.
if(MIDIGENESIS_BUILD_QT)
    set(_mg_qt_flag true)
    set(_mg_qt_other false)
else()
    set(_mg_qt_flag false)
    set(_mg_qt_other true)
endif()
add_test(NAME core.version_json_qt_flag COMMAND midigenesis --version --json)
set_tests_properties(core.version_json_qt_flag PROPERTIES PASS_REGULAR_EXPRESSION "\"qt\":${_mg_qt_flag}[,}]"
    FAIL_REGULAR_EXPRESSION "\"qt\":${_mg_qt_other}[,}]" TIMEOUT 60)
unset(_mg_qt_flag)
unset(_mg_qt_other)

# MG-645 (R6-003): build provenance. core.r6_revision_provenance: every revision written by the workspace service
# records compiler, /fp mode, build type and engine version; two-build fixture; pre-change revisions read `unknown`.
mg_test_program(mg_core_tests r6_revision_provenance_core_check core_standalone/r6_revision_provenance_check.cpp)
target_link_libraries(r6_revision_provenance_core_check PRIVATE mg_core)
mg_apply_flags(r6_revision_provenance_core_check)
add_test(NAME core.r6_revision_provenance COMMAND mg_core_tests r6_revision_provenance_core_check)
set_tests_properties(core.r6_revision_provenance PROPERTIES PASS_REGULAR_EXPRESSION "r6_revision_provenance_check: OK")
# cli.r6_version_json: `--version --json` of midigenesis (and midigenesis_ws, midigenesis_ws_mcp in Qt trees), the
# configure-time source commit capture (clean, -dirty, outside git) and the reproducibility manifest's build object.
set(_mg_r6vj_args $<TARGET_FILE:midigenesis> "${CMAKE_COMMAND}" "${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/r6_version_json")
if(MIDIGENESIS_BUILD_QT)
    list(APPEND _mg_r6vj_args $<TARGET_FILE:midigenesis_ws> $<TARGET_FILE:midigenesis_ws_mcp>)
endif()
mg_r7_converted_test(
    NAME cli.r6_version_json
    PROGRAM r6_version_json_check RUNNER mg_core_tests
    SOURCES "${PROJECT_SOURCE_DIR}/tests/scripts/r6_version_json_check.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS mg_core
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/scripts/r6_version_json_check.py)
add_test(NAME cli.r6_version_json
    COMMAND mg_core_tests r6_version_json_check ${_mg_r6vj_args})
set_tests_properties(cli.r6_version_json PROPERTIES PASS_REGULAR_EXPRESSION "r6_version_json_check: OK" TIMEOUT 300)
find_package(Git QUIET)
if(MIDIGENESIS_BUILD_QT)
    set_tests_properties(cli.r6_version_json PROPERTIES
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
if(GIT_EXECUTABLE)
    set_property(TEST cli.r6_version_json APPEND PROPERTY ENVIRONMENT "MG_GIT=${GIT_EXECUTABLE}")
endif()
# cli.usage_exit_code: exact exit code 2, tests/r6/end_user_paths/end_user_paths.cmake (MG-835).
