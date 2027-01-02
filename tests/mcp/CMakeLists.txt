# Per-area test list: mcp (MG-652, RP-167 P4). Included by tests/CMakeLists.txt with include(), so
# CMAKE_CURRENT_SOURCE_DIR is tests/ and CMAKE_CURRENT_BINARY_DIR is the tests build directory. Moved verbatim
# from tests/CMakeLists.txt; register new tests of this area here.

# MG-102 / research mismatch item 10 (C08): MusicXML writes tempo and key changes; what it cannot write is reported
# (fidelity report), and scores without such changes keep their pinned output hashes. Qt-free, every preset.
mg_test_program(mg_core_tests musicxml_fidelity_core_check core_standalone/musicxml_fidelity_check.cpp)
target_link_libraries(musicxml_fidelity_core_check PRIVATE mg_core)
mg_apply_flags(musicxml_fidelity_core_check)
add_test(NAME core.musicxml_fidelity_standalone COMMAND mg_core_tests musicxml_fidelity_core_check)
set_tests_properties(core.musicxml_fidelity_standalone PROPERTIES PASS_REGULAR_EXPRESSION "musicxml_fidelity_check: OK")

# MG-195: MusicXML returned by the export.musicxml MCP tool validates against the vendored MusicXML 4.0 XSD (every preset).
mg_test_program(mg_core_tests mcp_export_dump tools/mcp_export_dump.cpp)
target_link_libraries(mcp_export_dump PRIVATE mg_mcp)
mg_apply_flags(mcp_export_dump)
# MG-860 (R6-285): validated with mg_musicxml_xsd (libxml2, offline); without a usable libxml2 the test is skipped with
# the configure-time reason (exit 77), never passed.
get_property(_mg860_mcp_skip GLOBAL PROPERTY MG_MUSICXML_XSD_SKIP_REASON)
if(TARGET mg_musicxml_xsd)
  set(_mg860_mcp_arg "-DVALIDATOR=$<TARGET_FILE:mg_musicxml_xsd>")
else()
  set(_mg860_mcp_arg "-DSKIP_REASON=${_mg860_mcp_skip}")
endif()
add_test(NAME mcp.export_musicxml_xsd
    COMMAND ${CMAKE_COMMAND} "-DDUMP=$<TARGET_FILE:mg_core_tests>" "-DPROGRAM=mcp_export_dump" "-DXSD=${MG_FIXTURE_DIR}/musicxml/xsd-4.0"
            "${_mg860_mcp_arg}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mcp_musicxml_xsd"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_musicxml_xsd_test.cmake")
set_tests_properties(mcp.export_musicxml_xsd PROPERTIES PASS_REGULAR_EXPRESSION "mcp_musicxml_xsd: OK" SKIP_RETURN_CODE 77 TIMEOUT 300)
# MG-195: only export.render can be granted on the command line; anything else is a usage error (exit 2, nothing on stdout).
add_test(NAME mcp.stdio_bad_grant
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis_mcp> -DINPUT=${MG_FIXTURE_DIR}/mcp/interop/modern_2026-07-28.in.jsonl
            "-DSERVER_ARGS=--grant|shell.exec" -DEXPECT_EXIT=2 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_stdio_test.cmake")
# MG-197: resources and prompts over stdio (2026-07-28): lists, reads, refusals, prompt injection escaped, unsupported methods.
add_test(NAME mcp.stdio_resources
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis_mcp> -DVERSION=${PROJECT_VERSION} -DSERVER_ARGS=--verbose -DMIN_STDERR_LINES=3
            -DTOOLS_CATALOG=${MG_FIXTURE_DIR}/mcp/interop/tools.catalog.txt -DHEADER_DIR=${PROJECT_SOURCE_DIR}/include
            -DINPUT=${MG_FIXTURE_DIR}/mcp/interop/resources_2026-07-28.in.jsonl
            -DEXPECTED=${MG_FIXTURE_DIR}/mcp/interop/resources_2026-07-28.expected.jsonl -DEXPECT_LINES=12
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_stdio_test.cmake")
# MG-196: project.mutate can never be granted on the command line.
add_test(NAME mcp.stdio_grant_project_mutate
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis_mcp> -DINPUT=${MG_FIXTURE_DIR}/mcp/interop/modern_2026-07-28.in.jsonl
            "-DSERVER_ARGS=--grant|project.mutate" -DEXPECT_EXIT=2 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_stdio_test.cmake")

# MG-184: process-level MCP stdio interoperability and stdout purity (CMake script mode; every preset).
set(_mcp_interop "${MG_FIXTURE_DIR}/mcp/interop")
# MG-651: structural goldens - tools/list through the shared catalogue, header hashes masked (tests/cmake/mcp_stdio_test.cmake).
set(_mcp_structural -DTOOLS_CATALOG=${MG_FIXTURE_DIR}/mcp/interop/tools.catalog.txt -DHEADER_DIR=${PROJECT_SOURCE_DIR}/include)
set(_mcp_stdio_common -DEXE=$<TARGET_FILE:midigenesis_mcp> -DVERSION=${PROJECT_VERSION} -DSERVER_ARGS=--verbose -DMIN_STDERR_LINES=3 ${_mcp_structural})
add_test(NAME mcp.stdio_legacy
    COMMAND ${CMAKE_COMMAND} ${_mcp_stdio_common} -DINPUT=${_mcp_interop}/legacy_2025-11-25.in.jsonl
            -DEXPECTED=${_mcp_interop}/legacy_2025-11-25.expected.jsonl -DEXPECT_LINES=8 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_stdio_test.cmake"
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
add_test(NAME mcp.stdio_modern
    COMMAND ${CMAKE_COMMAND} ${_mcp_stdio_common} -DINPUT=${_mcp_interop}/modern_2026-07-28.in.jsonl
            -DEXPECTED=${_mcp_interop}/modern_2026-07-28.expected.jsonl -DEXPECT_LINES=7 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_stdio_test.cmake"
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
add_test(NAME mcp.stdio_noise
    COMMAND ${CMAKE_COMMAND} ${_mcp_stdio_common} -DINPUT=${_mcp_interop}/noise.in.jsonl -DMAKE_OVERSIZED=1
            -DEXPECTED=${_mcp_interop}/noise.expected.jsonl -DEXPECT_LINES=11 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_stdio_test.cmake"
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
# The server must answer while stdin stays open (interactive MCP clients); piping a whole file would hide buffering bugs.
find_package(Python3 3.10 COMPONENTS Interpreter)  # kept: later included files may use Python3_EXECUTABLE
# MG-611 core.role_toolsets_doc: mg_repo_check role-toolsets-doc, tests/repo_check/batches/r6-280.cmake (MG-862).
mg_r7_converted_test(
    NAME mcp.stdio_interactive
    PROGRAM mcp_interactive_check RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mcp_interactive_check.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS mg_mcp
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/scripts/mcp_interactive_check.py)
add_test(NAME mcp.stdio_interactive COMMAND mg_core_tests mcp_interactive_check $<TARGET_FILE:midigenesis_mcp>)
set_tests_properties(mcp.stdio_interactive PROPERTIES PASS_REGULAR_EXPRESSION "mcp_interactive: OK")
# MG-201: a scripted MCP host drives a compose-analyze-revise-export session through the real executable in both eras, offline.
mg_r7_converted_test(
    NAME mcp.end_to_end
    PROGRAM mcp_end_to_end RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mcp_end_to_end.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS mg_mcp
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/scripts/mcp_end_to_end.py)
# MG-1199: run through the temp_leak stamp runner (tests/cmake/MidiGenesisParamTests.cmake)
mg_test_stamp_command(mcp.end_to_end _mg_stamped_cmd mg_core_tests mcp_end_to_end $<TARGET_FILE:midigenesis_mcp>)
add_test(NAME mcp.end_to_end COMMAND ${_mg_stamped_cmd})
set_tests_properties(mcp.end_to_end PROPERTIES PASS_REGULAR_EXPRESSION "mcp_end_to_end: OK" TIMEOUT 300)
# MG-199 fixture freshness (MG-968): the cmake -P generator regenerates the adversarial fixture and compares it with
# the committed copy (CRLF read as LF).
mg_r7_converted_test(
    NAME mcp.adversarial_fixture_fresh
    SCRIPT tests/scripts/mcp_adversarial_fixture.cmake
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES
    ALLOW_LINKS
    FIXTURES "${PROJECT_SOURCE_DIR}/tests/fixtures/mcp/fuzz"
    OLD_HARNESS tests/scripts/mcp_adversarial_fixture.py)
add_test(NAME mcp.adversarial_fixture_fresh
    COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/adversarial_fixture_fresh"
            -P "${PROJECT_SOURCE_DIR}/tests/scripts/mcp_adversarial_fixture.cmake")
set_tests_properties(mcp.adversarial_fixture_fresh PROPERTIES PASS_REGULAR_EXPRESSION "adversarial fixture fresh: OK lines=28" TIMEOUT 60)
# Planted MCP server for the MG-968 mutation cases only (evidence/mutation-run.cmake); no CTest runs it.
mg_test_program(mg_core_tests mcp_buffering_standin "${CMAKE_CURRENT_SOURCE_DIR}/scripts/standins/mcp_buffering_standin.cpp")
target_link_libraries(mcp_buffering_standin PRIVATE mg_test_harness)
mg_apply_flags(mcp_buffering_standin)
# Negative control: the purity check must reject a program that prints a banner on stdout (the CLI's version line).
add_test(NAME mcp.stdio_purity_negative
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis> -DINPUT=${_mcp_interop}/modern_2026-07-28.in.jsonl
            -DSERVER_ARGS=--version -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_stdio_test.cmake"
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
set_tests_properties(mcp.stdio_purity_negative PROPERTIES WILL_FAIL TRUE)
# MG-185: an invalid workspace root stops the server before serving (exit 2, nothing on stdout).
add_test(NAME mcp.stdio_bad_root
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis_mcp> -DINPUT=${_mcp_interop}/modern_2026-07-28.in.jsonl
            "-DSERVER_ARGS=--root|${CMAKE_CURRENT_BINARY_DIR}/no-such-workspace-root" -DEXPECT_EXIT=2
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_stdio_test.cmake"
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
add_test(NAME mcp.stdio_usage
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis_mcp> -DINPUT=${_mcp_interop}/modern_2026-07-28.in.jsonl
            -DSERVER_ARGS=--no-such-flag -DEXPECT_EXIT=2 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_stdio_test.cmake"
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")

# MG-198: host configuration generator (prints only; never serves, never writes a file).
add_test(NAME mcp.print_config
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis_mcp>
            "-DARGS=--print-config|all|--exe|E:/Apps/MidiGenesis/mcp/midigenesis_mcp.exe|--root|D:/Music/Midi Genesis|--grant|candidate.write"
            "-DEXPECT_EXE=E:/Apps/MidiGenesis/mcp/midigenesis_mcp.exe" -DEXPECT_ARGS=4
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_print_config_test.cmake")
set_tests_properties(mcp.print_config PROPERTIES PASS_REGULAR_EXPRESSION "mcp_print_config: OK")
add_test(NAME mcp.print_config_refused
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis_mcp> "-DARGS=--print-config|claude-desktop|--root|relative/music"
            -DEXPECT_EXIT=2 -DEXPECT_CODE=mcp.hostconfig.relative_path -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_print_config_test.cmake")
set_tests_properties(mcp.print_config_refused PROPERTIES PASS_REGULAR_EXPRESSION "mcp_print_config: OK")
add_test(NAME mcp.print_config_bad_host
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis_mcp> "-DARGS=--print-config|vscode"
            -DEXPECT_EXIT=2 -DEXPECT_CODE=mcp.hostconfig.bad_host -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_print_config_test.cmake")
set_tests_properties(mcp.print_config_bad_host PROPERTIES PASS_REGULAR_EXPRESSION "mcp_print_config: OK")
# MG-200: the committed tool catalog equals the generated one (counts, 0 aliases).
add_test(NAME mcp.tool_catalog_current
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis_mcp> "-DDOC=${PROJECT_SOURCE_DIR}/tests/resources/generated/mcp/tool-catalog.md"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_catalog_test.cmake")
set_tests_properties(mcp.tool_catalog_current PROPERTIES PASS_REGULAR_EXPRESSION "mcp_catalog: OK")

# MG-658 (R6-251): direct test of the mgl.registers input bounds (MG-638 FR-009) at both edges of each bound; Qt-free
# (mg_mcp links only mg_core), every preset. Shown to fail on a planted defect (.autonomy/evidence/MG-658).
mg_test_program(mg_core_tests r6_mcp_registers_bounds_check r6/hardening/mcp_registers_bounds_check.cpp)
target_link_libraries(r6_mcp_registers_bounds_check PRIVATE mg_mcp)
mg_apply_flags(r6_mcp_registers_bounds_check)
add_test(NAME unit.mcp_mgl_registers_bounds COMMAND mg_core_tests r6_mcp_registers_bounds_check "${MG_FIXTURE_DIR}")
set_tests_properties(unit.mcp_mgl_registers_bounds PROPERTIES PASS_REGULAR_EXPRESSION "r6_mcp_registers_bounds_check: OK" TIMEOUT 300)
# MG-830 (R6-254, RP-178 F3-04): export.midi and song.export return the export report (rewrites, key approximations) of
# the file they return, equal to the core report every CLI path prints; Qt-free (mg_mcp links only mg_core).
mg_test_program(mg_core_tests r6_mcp_export_report_check r6/midi_fidelity/mcp_export_report_check.cpp)
target_link_libraries(r6_mcp_export_report_check PRIVATE mg_mcp)
mg_apply_flags(r6_mcp_export_report_check)
add_test(NAME unit.r6_mcp_export_report COMMAND mg_core_tests r6_mcp_export_report_check "${MG_FIXTURE_DIR}")
set_tests_properties(unit.r6_mcp_export_report PROPERTIES PASS_REGULAR_EXPRESSION "r6_mcp_export_report_check: OK" TIMEOUT 300)


# MG-831 (R6-255, RP-178 F4-01): `midigenesis mgl validate` and MCP mgl.validate (midigenesis_mcp and, in Qt builds,
# midigenesis_ws_mcp) give the same verdict and diagnostics over the RP-178 area-4 corpus, the guide examples and the
# transport-refused sources. Runs the shipped executables; the Qt host runs offscreen with the Qt bin on PATH.
mg_test_program(mg_core_tests r6_mcp_validate_parity "${PROJECT_SOURCE_DIR}/tests/r6/mgl_parity/parity_check.cpp")
target_link_libraries(r6_mcp_validate_parity PRIVATE mg_core)
mg_apply_flags(r6_mcp_validate_parity)
set(_mg831_args $<TARGET_FILE:midigenesis> "${PROJECT_SOURCE_DIR}/tests/r6/mgl_parity/corpus" "${PROJECT_SOURCE_DIR}"
    "${CMAKE_CURRENT_BINARY_DIR}/r6_mcp_validate_parity" $<TARGET_FILE:midigenesis_mcp>)
if(TARGET midigenesis_ws_mcp)
    list(APPEND _mg831_args $<TARGET_FILE:midigenesis_ws_mcp> $<TARGET_FILE:midigenesis_ws>)
endif()
add_test(NAME unit.r6_mcp_validate_matches_cli COMMAND mg_core_tests r6_mcp_validate_parity ${_mg831_args})
set_tests_properties(unit.r6_mcp_validate_matches_cli PROPERTIES PASS_REGULAR_EXPRESSION "r6_mcp_validate_parity: OK" TIMEOUT 300)
if(TARGET midigenesis_ws_mcp AND MG_QT_BIN_DIR)
    set_tests_properties(unit.r6_mcp_validate_matches_cli PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins"
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${MG_QT_BIN_DIR}")
endif()

# MG-2721: one person's session through the seven RP-178 fixes (MG-828..MG-834), and the same with each fix taken out. Needs the
# workspace programs, so the Qt-free build has neither test.
if(TARGET midigenesis_ws_mcp AND TARGET midigenesis_ws)
    mg_test_program(mg_core_tests rp178_journey_check "${PROJECT_SOURCE_DIR}/tests/r6/rp178_journey/rp178_journey_check.cpp")
    target_link_libraries(rp178_journey_check PRIVATE mg_core)
    mg_apply_flags(rp178_journey_check)
    add_test(NAME backlog.r8_448.ac01 COMMAND mg_core_tests rp178_journey_check $<TARGET_FILE:midigenesis_ws_mcp> $<TARGET_FILE:midigenesis_ws>
             $<TARGET_FILE:midigenesis> "${PROJECT_SOURCE_DIR}/tests/r6/mgl_parity/corpus" "${CMAKE_CURRENT_BINARY_DIR}/r8_448")
    set_tests_properties(backlog.r8_448.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "rp178_journey_check: OK" TIMEOUT 300)
    add_test(NAME backlog.r8_448.ac01_plants COMMAND ${CMAKE_COMMAND} -DTESTS=$<TARGET_FILE:mg_core_tests> -DWS_MCP=$<TARGET_FILE:midigenesis_ws_mcp>
             -DWS=$<TARGET_FILE:midigenesis_ws> -DCLI=$<TARGET_FILE:midigenesis> "-DCORPUS=${PROJECT_SOURCE_DIR}/tests/r6/mgl_parity/corpus"
             "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r8_448_plants" -P "${PROJECT_SOURCE_DIR}/tests/r6/rp178_journey/plants.cmake")
    set_tests_properties(backlog.r8_448.ac01_plants PROPERTIES TIMEOUT 600)
    if(MG_QT_BIN_DIR)
        set_tests_properties(backlog.r8_448.ac01 backlog.r8_448.ac01_plants PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins"
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${MG_QT_BIN_DIR}")
    endif()
endif()

# MG-2724: the words of the hints for an unknown engine and for a missing or other header, from the real command and the real MCP host.
mg_test_program(mg_core_tests mgl_hint_text_check "${PROJECT_SOURCE_DIR}/tests/r6/mgl_parity/hint_text_check.cpp")
target_link_libraries(mgl_hint_text_check PRIVATE mg_core)
mg_apply_flags(mgl_hint_text_check)
foreach(_mg2724 ac03:engine ac04:header)
    string(REPLACE ":" ";" _mg2724 "${_mg2724}")
    list(GET _mg2724 0 _mg2724_ac)
    list(GET _mg2724 1 _mg2724_mode)
    add_test(NAME backlog.r8_451.${_mg2724_ac} COMMAND mg_core_tests mgl_hint_text_check ${_mg2724_mode} $<TARGET_FILE:midigenesis>
             $<TARGET_FILE:midigenesis_mcp> "${CMAKE_CURRENT_BINARY_DIR}/mgl_hint_text_${_mg2724_mode}")
    set_tests_properties(backlog.r8_451.${_mg2724_ac} PROPERTIES PASS_REGULAR_EXPRESSION "mgl_hint_text_check: OK ${_mg2724_mode}" TIMEOUT 300)
endforeach()

# MG-3591 (FR-006, SC-004): every MCP tool with a track (lane) field takes "id:<n>"; plan tools refuse a shared name or
# the id of a shared-name track (lane.ambiguous) and an unknown id (lane.unknown); export.midi returns the channel plan.
mg_test_program(mg_core_tests lane_id_fields_check mcp/lane_id_fields_check.cpp)
target_link_libraries(lane_id_fields_check PRIVATE mg_mcp)
mg_apply_flags(lane_id_fields_check)
add_test(NAME mcp.lane_id_fields COMMAND mg_core_tests lane_id_fields_check)
set_tests_properties(mcp.lane_id_fields PROPERTIES PASS_REGULAR_EXPRESSION "lane_id_fields_check: OK" TIMEOUT 300)

# MG-4285: a storing tool that finishes after its time limit names what it stored; a refusal at the time limit stored nothing. The same when
# the answer of song.merge or another storing tool is lost in another way (too large, wrong form, unexpected error).
# MG-4283: the approval sentence of edit.apply says how the music is kept, and that way works; full storage names what can be done.
mg_test_program(mg_core_tests mcp_late_answer_check core_standalone/mcp_late_answer_check.cpp)
target_link_libraries(mcp_late_answer_check PRIVATE mg_mcp)
target_include_directories(mcp_late_answer_check PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/support")
mg_apply_flags(mcp_late_answer_check)
add_test(NAME mcp.mg4285.late_answers COMMAND mg_core_tests mcp_late_answer_check late)
add_test(NAME mcp.mg4285.stored_merge COMMAND mg_core_tests mcp_late_answer_check merge)
add_test(NAME mcp.mg4285.lost_answers COMMAND mg_core_tests mcp_late_answer_check lost)
add_test(NAME mcp.mg4285.kept_patch COMMAND mg_core_tests mcp_late_answer_check patch)
add_test(NAME mcp.mg4283.approval_sentence COMMAND mg_core_tests mcp_late_answer_check approval)
add_test(NAME mcp.mg4283.full_storage COMMAND mg_core_tests mcp_late_answer_check storage)
set_tests_properties(mcp.mg4285.late_answers mcp.mg4285.stored_merge mcp.mg4285.lost_answers mcp.mg4285.kept_patch mcp.mg4283.approval_sentence mcp.mg4283.full_storage PROPERTIES PASS_REGULAR_EXPRESSION "mcp_late_answer_check: OK" TIMEOUT 300)

# MG-5371: answers with text from a song say that it is data, and no other answer does.
mg_test_program(mg_core_tests song_text_mark_check core_standalone/song_text_mark_check.cpp)
target_link_libraries(song_text_mark_check PRIVATE mg_mcp)
target_include_directories(song_text_mark_check PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/support")
mg_apply_flags(song_text_mark_check)
add_test(NAME backlog.mg_5371.song_text_marked COMMAND mg_core_tests song_text_mark_check "${CMAKE_CURRENT_SOURCE_DIR}/ai/boundary/song-text-tools.tsv"
    "${CMAKE_CURRENT_SOURCE_DIR}/ai/boundary/free-text-fields.tsv")
set_tests_properties(backlog.mg_5371.song_text_marked PROPERTIES PASS_REGULAR_EXPRESSION "song_text_mark: OK" TIMEOUT 300)

# MG-4283: the introduction of both servers, the tool descriptions and the refusal of song.merge tell an AI client the truth.
mg_test_program(mg_core_tests mcp_texts_check core_standalone/mcp_texts_check.cpp)
target_link_libraries(mcp_texts_check PRIVATE mg_mcp)
target_include_directories(mcp_texts_check PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/support")
mg_apply_flags(mcp_texts_check)
add_test(NAME mcp.mg4283.ai_texts COMMAND mg_core_tests mcp_texts_check)
set_tests_properties(mcp.mg4283.ai_texts PROPERTIES PASS_REGULAR_EXPRESSION "mcp_texts_check: OK" TIMEOUT 300)

# MG-4283: the studio's own AI roles are sent the same tool descriptions as before.
mg_test_program(mg_core_tests role_tool_texts_check core_standalone/role_tool_texts_check.cpp)
target_link_libraries(role_tool_texts_check PRIVATE mg_mcp)
mg_apply_flags(role_tool_texts_check)
add_test(NAME mcp.mg4283.role_texts COMMAND mg_core_tests role_tool_texts_check "${MG_FIXTURE_DIR}/mcp/role-tool-texts.tsv")
set_tests_properties(mcp.mg4283.role_texts PROPERTIES PASS_REGULAR_EXPRESSION "role_tool_texts_check: OK" TIMEOUT 300)

# MG-4292 (US3): export.midi, export.musicxml and song.export name each muted part in `muted_parts`; every other field is
# as before. Qt-free, in-process registry and server, temporary folders, no network or provider.
mg_test_program(mg_core_tests mg4292_muted_part_mcp_check core_standalone/mg4292_muted_part_mcp_check.cpp)
target_link_libraries(mg4292_muted_part_mcp_check PRIVATE mg_mcp)
mg_apply_flags(mg4292_muted_part_mcp_check)
add_test(NAME mcp.mg4292.muted_part COMMAND mg_core_tests mg4292_muted_part_mcp_check)
set_tests_properties(mcp.mg4292.muted_part PROPERTIES PASS_REGULAR_EXPRESSION "mg4292_muted_part_mcp_check: OK" TIMEOUT 300)

# MG-2366 (extends MG-196): resources are listed only under their read-only grant and read only when listed; the planted
# MG-196 unfiltered list is caught. Qt-free, in-process servers, no network or provider.
mg_test_program(mg_core_tests resource_grant_check mcp/resource_grant_check.cpp)
target_link_libraries(resource_grant_check PRIVATE mg_mcp)
mg_apply_flags(resource_grant_check)
add_test(NAME backlog.r8_093.ac01 COMMAND mg_core_tests resource_grant_check)
set_tests_properties(backlog.r8_093.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "resource_grant_check: OK" TIMEOUT 300)

# MG-2369 (extends MG-201): `midigenesis mgl validate --json` equals MCP mgl.validate over the MG-831 corpus, the examples
# and a plan with over 100 diagnostics (ac01); paged score tools show each item and each bar once (ac02). Planted faults:
# the MG-201-era CLI shape and repeating/skipping pagers. Offline.
mg_test_program(mg_core_tests validate_page_parity_check mcp/validate_page_parity_check.cpp)
target_link_libraries(validate_page_parity_check PRIVATE mg_mcp)
mg_apply_flags(validate_page_parity_check)
add_test(NAME backlog.r8_096.ac01 COMMAND mg_core_tests validate_page_parity_check validate $<TARGET_FILE:midigenesis>
         "${PROJECT_SOURCE_DIR}/tests/r6/mgl_parity/corpus" "${PROJECT_SOURCE_DIR}/examples" "${CMAKE_CURRENT_BINARY_DIR}/backlog_r8_096_ac01")
set_tests_properties(backlog.r8_096.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "validate_page_parity_check: OK validate" TIMEOUT 600)
add_test(NAME backlog.r8_096.ac02 COMMAND mg_core_tests validate_page_parity_check paging)
set_tests_properties(backlog.r8_096.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "validate_page_parity_check: OK paging" TIMEOUT 300)

# MG-4024: the place of a warning is the same from the command line and from mgl.validate, mgl.lint and mgl.format.
mg_test_program(mg_core_tests mg4024_place_same_check mcp/mg4024_place_same_check.cpp)
target_link_libraries(mg4024_place_same_check PRIVATE mg_mcp)
mg_apply_flags(mg4024_place_same_check)
add_test(NAME mgl.validate.place_same_in_cli_and_mcp COMMAND mg_core_tests mg4024_place_same_check $<TARGET_FILE:midigenesis>
         "${CMAKE_CURRENT_BINARY_DIR}/mg4024_place_same")
set_tests_properties(mgl.validate.place_same_in_cli_and_mcp PROPERTIES PASS_REGULAR_EXPRESSION "mg4024_place_same_check: OK" TIMEOUT 300)

# MG-3634 (F25): CLI and MCP parity of the MG Chart commands (map coverage, equal outcomes, refusals, size caps, client
# path refusal, budget cancellation). tests/mcp/chart_cli_parity.cmake runs the CLI, chart_cli_parity_check the tools.
mg_test_program(mg_core_tests chart_cli_parity_check mcp/chart_cli_parity_check.cpp)
target_link_libraries(chart_cli_parity_check PRIVATE mg_mcp)
mg_apply_flags(chart_cli_parity_check)
add_test(NAME mcp.chart_cli_parity
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DRUNNER=$<TARGET_FILE:mg_core_tests>"
            "-DROOT=${PROJECT_SOURCE_DIR}" "-DFIXTURE=${MG_FIXTURE_DIR}/chart/funk-002.mgchart"
            "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/chart_cli_parity" "-DPYTHON=${MG_EXPERIMENT_PYTHON}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/mcp/chart_cli_parity.cmake")
set_tests_properties(mcp.chart_cli_parity PROPERTIES PASS_REGULAR_EXPRESSION "chart_cli_parity_check: OK" TIMEOUT 600)
# MG-4141: MCP chart.write and chart.morph keep the parent's text for an edit that changes no note and return the
# register-overlap list of the command line (midigenesis_mcp over stdio).
add_test(NAME mcp.chart_noop
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DMCP=$<TARGET_FILE:midigenesis_mcp>"
            "-DFIXTURE=${MG_FIXTURE_DIR}/chart/funk-002.mgchart" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/chart_noop"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/mcp/chart_noop.cmake")
set_tests_properties(mcp.chart_noop PROPERTIES PASS_REGULAR_EXPRESSION "chart_noop: OK" TIMEOUT 600)

# MG-1709 (CAP-0254 AC-2): one plan size limit and message for `midigenesis mgl validate|format` and MCP
# mgl.validate|format. tests/mcp/plan_size_parity.cmake runs the CLI, plan_size_parity_check the tools and the comparison.
mg_test_program(mg_core_tests plan_size_parity_check mcp/plan_size_parity_check.cpp)
target_link_libraries(plan_size_parity_check PRIVATE mg_mcp)
mg_apply_flags(plan_size_parity_check)
add_test(NAME backlog.cap_0254.ac02_plan_size_limit_parity
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DRUNNER=$<TARGET_FILE:mg_core_tests>"
            "-DPLAN=${PROJECT_SOURCE_DIR}/examples/morning_canon.mgl" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/plan_size_parity"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/mcp/plan_size_parity.cmake")
set_tests_properties(backlog.cap_0254.ac02_plan_size_limit_parity PROPERTIES
    PASS_REGULAR_EXPRESSION "plan_size_parity_check: OK \\(3 cases, 12 calls, planted mismatches caught 2/2\\)" TIMEOUT 300)

# MG-2961 (additions to MG-183): code-execution words are refused as tool names and capabilities; the four shipped
# registries hold no shell, process, file, network or code tool, no approve/lock tool, and merge tools only under the
# person's --grant-merge; two planted faults prove the scan. Qt-free, offline.
mg_test_program(mg_core_tests forbidden_capability_check mcp/forbidden_capability_check.cpp)
target_link_libraries(forbidden_capability_check PRIVATE mg_mcp)
mg_apply_flags(forbidden_capability_check)
add_test(NAME backlog.mg_2961.ac01_code_tools_refused COMMAND mg_core_tests forbidden_capability_check code)
set_tests_properties(backlog.mg_2961.ac01_code_tools_refused PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION
    "forbidden_capability_check: OK code \\(15 names, 15 capabilities refused, 3 legal names kept, size limits 2/2\\)")
add_test(NAME backlog.mg_2961.ac01_shipped_registries_clean COMMAND mg_core_tests forbidden_capability_check shipped)
set_tests_properties(backlog.mg_2961.ac01_shipped_registries_clean PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION
    "forbidden_capability_check: OK shipped \\(4 registries, [0-9]+ tools, 0 findings")
add_test(NAME backlog.mg_2961.ac01_planted COMMAND mg_core_tests forbidden_capability_check planted)
set_tests_properties(backlog.mg_2961.ac01_planted PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION
    "forbidden_capability_check: OK planted \\(2/2 caught\\)")

# MG-3694: the interface index (tests/resources/generated/reference/interfaces/interface-index.json). The driver captures
# the chart parity map above (chart_cli_parity_check --print-json) and runs `mg_repo_check interface-index`, which joins
# it with the studio action audit, the CLI-GUI parity map, the matcher registry, the schema literals and the ledger.
if(TARGET mg_repo_check)
    add_test(NAME governance.interface_index
        COMMAND ${CMAKE_COMMAND} "-DRUNNER=$<TARGET_FILE:mg_core_tests>" "-DRC_EXE=$<TARGET_FILE:mg_repo_check>"
                "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/interface_index" -DMODE=check
                -P "${CMAKE_CURRENT_SOURCE_DIR}/governance/interface_index/interface_index.cmake")
    set_tests_properties(governance.interface_index PROPERTIES TIMEOUT 300
        PASS_REGULAR_EXPRESSION "interface index: [0-9]+ rows .*, 0 defects" LABELS generated-staleness)
    add_test(NAME governance.interface_index_selftest
        COMMAND ${CMAKE_COMMAND} "-DRC_EXE=$<TARGET_FILE:mg_repo_check>" "-DROOT=${PROJECT_SOURCE_DIR}" -DMODE=selftest
                -P "${CMAKE_CURRENT_SOURCE_DIR}/governance/interface_index/interface_index.cmake")
    set_tests_properties(governance.interface_index_selftest PROPERTIES TIMEOUT 120
        PASS_REGULAR_EXPRESSION "interface-index self-test: OK")
endif()

# MG-3839 (MG-2199 part 2, user flow W7-106): the song workspace tool server midigenesis_ws_mcp over stdio end to end
# (initialize, tools/list, song.read, song.propose, clean exit, workspace reopened), driven interactively; the same
# checker fails on the MG-968 stand-in's planted modes (wrong read reply, error on propose, buffering, hang, stray line)
# and passes on its faithful relay. Qt builds only (the workspace store); own temporary folder, so not RUN_SERIAL.
if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws_mcp AND TARGET mg_workspace_qt)
    mg_test_program(mg_qt_tests ws_stdio_flow "${CMAKE_CURRENT_SOURCE_DIR}/mcp/ws_stdio_flow_test.cpp")
    target_link_libraries(ws_stdio_flow PRIVATE mg_core mg_workspace_qt Qt6::Test Qt6::Core)
    target_compile_definitions(ws_stdio_flow PRIVATE MG_WS_MCP_EXE="$<TARGET_FILE:midigenesis_ws_mcp>"
                                                     MG_CORE_TESTS_EXE="$<TARGET_FILE:mg_core_tests>")
    set_target_properties(ws_stdio_flow PROPERTIES AUTOMOC ON)
    mg_apply_flags(ws_stdio_flow)
    add_dependencies(ws_stdio_flow midigenesis_ws_mcp)
    add_test(NAME mcp.ws_stdio_flow COMMAND mg_qt_tests ws_stdio_flow)
    set_tests_properties(mcp.ws_stdio_flow PROPERTIES TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-1953 (specs/1953-mg-1953-mcp-and-role-tools-system-guard): the run's calls-per-turn setting reaches role tool loops
# (AC-1), midigenesis_mcp exits 0 when its client closes stdout (AC-2) and the plan tool loop stops at the first valid
# check (AC-4). Scripted mock providers and local stdio programs only. Each _planted test passes only when its oracle
# catches the planted fault.
mg_test_program(mg_core_tests system_guard_check core_standalone/system_guard_check.cpp)
target_link_libraries(system_guard_check PRIVATE mg_core)
mg_apply_flags(system_guard_check)
add_test(NAME backlog.cap_0404.ac01_calls_per_turn_option COMMAND mg_core_tests system_guard_check calls-per-turn)
set_tests_properties(backlog.cap_0404.ac01_calls_per_turn_option PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "system_guard_check: OK calls-per-turn")
add_test(NAME backlog.cap_0404.ac01_calls_per_turn_option_planted COMMAND mg_core_tests system_guard_check calls-per-turn-planted)
set_tests_properties(backlog.cap_0404.ac01_calls_per_turn_option_planted PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "system_guard_check: OK planted \\(calls-per-turn-planted caught\\)")
add_test(NAME ai.plan_loop_stops_on_valid COMMAND mg_core_tests system_guard_check plan-loop)
set_tests_properties(ai.plan_loop_stops_on_valid PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "system_guard_check: OK plan-loop")
add_test(NAME ai.plan_loop_stops_on_valid_planted COMMAND mg_core_tests system_guard_check plan-loop-planted)
set_tests_properties(ai.plan_loop_stops_on_valid_planted PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "system_guard_check: OK planted \\(plan-loop-planted caught\\)")
mg_test_program(mg_core_tests mcp_closed_stdout_check "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mcp_closed_stdout_check.cpp")
target_link_libraries(mcp_closed_stdout_check PRIVATE mg_test_harness)
mg_apply_flags(mcp_closed_stdout_check)
add_test(NAME mcp.exit_on_closed_stdout COMMAND mg_core_tests mcp_closed_stdout_check $<TARGET_FILE:midigenesis_mcp>)
set_tests_properties(mcp.exit_on_closed_stdout PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "mcp_closed_stdout: OK")
add_test(NAME mcp.exit_on_closed_stdout_planted COMMAND mg_core_tests mcp_closed_stdout_check $<TARGET_FILE:mg_core_tests> --program mcp_buffering_standin)
set_tests_properties(mcp.exit_on_closed_stdout_planted PROPERTIES TIMEOUT 120 ENVIRONMENT "MG_MCP_STANDIN_MODE=closed-stdout-hang"
    PASS_REGULAR_EXPRESSION "FAIL: the server was still running 15 s after its stdout was closed \\(hang\\) \\[MCS-003\\]")

# MG-1710 (specs/1710-mg-1710-mcp-and-role-tools-operator-guard): mgl.lint answers ok false for invalid plans (AC-2), and
# midigenesis_ws_mcp refuses a missing or path-like --grant-merge branch at launch (AC-3; Qt builds only, own temp folder).
mg_test_program(mg_core_tests mgl_lint_invalid_check core_standalone/mgl_lint_invalid_check.cpp)
target_link_libraries(mgl_lint_invalid_check PRIVATE mg_mcp)
mg_apply_flags(mgl_lint_invalid_check)
add_test(NAME backlog.cap_0255.ac02_mgl_lint_invalid_plan_not_ok COMMAND mg_core_tests mgl_lint_invalid_check)
set_tests_properties(backlog.cap_0255.ac02_mgl_lint_invalid_plan_not_ok PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "mgl_lint_invalid_check: OK \\(2 invalid plans not ok, valid plan ok\\)")
# MG-4674: where a campaign stops; one first reading of JSON plans with the plan limits, and old plans in mgl.lint.
mg_test_program(mg_core_tests campaign_stop_check core_standalone/campaign_stop_check.cpp)
target_link_libraries(campaign_stop_check PRIVATE mg_core)
mg_apply_flags(campaign_stop_check)
add_test(NAME core.campaign_stop COMMAND mg_core_tests campaign_stop_check "${CMAKE_CURRENT_BINARY_DIR}/mg4674_campaign_stop")
set_tests_properties(core.campaign_stop PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "campaign_stop_check: OK")
mg_test_program(mg_core_tests plan_limits_check core_standalone/plan_limits_check.cpp)
target_link_libraries(plan_limits_check PRIVATE mg_mcp)
mg_apply_flags(plan_limits_check)
add_test(NAME core.plan_limits COMMAND mg_core_tests plan_limits_check "${CMAKE_SOURCE_DIR}/tests/fixtures/mgl/format")
set_tests_properties(core.plan_limits PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "plan_limits_check: OK")
# MG-4121 (re-check of MG-1710): mgl.lint agrees with mgl.validate on "not ok" (named plans, every invalid fixture,
# valid plans unchanged), each case with today's handler as the planted fault.
mg_test_program(mg_core_tests mgl_lint_validate_check core_standalone/mgl_lint_validate_check.cpp)
target_link_libraries(mgl_lint_validate_check PRIVATE mg_mcp)
mg_apply_flags(mgl_lint_validate_check)
foreach(_mg4121_case IN ITEMS named fixtures valid)
    add_test(NAME mcp.mg4121_lint_validate.${_mg4121_case}
             COMMAND mg_core_tests mgl_lint_validate_check ${_mg4121_case} "${CMAKE_SOURCE_DIR}/tests/fixtures/mgl")
    set_tests_properties(mcp.mg4121_lint_validate.${_mg4121_case} PROPERTIES TIMEOUT 600
        PASS_REGULAR_EXPRESSION "mgl_lint_validate_check ${_mg4121_case}: OK")
endforeach()
# MG-5331: `midigenesis mgl validate --lint --json` answers ok false for each plan that the plan check refuses, as mgl.lint does.
mg_test_program(mg_core_tests mgl_lint_cli_check "${CMAKE_CURRENT_SOURCE_DIR}/mcp/mgl_lint_cli_check.cpp")
target_link_libraries(mgl_lint_cli_check PRIVATE mg_mcp)
mg_apply_flags(mgl_lint_cli_check)
add_test(NAME backlog.mg_5331.ac01_refused_plans COMMAND mg_core_tests mgl_lint_cli_check refused $<TARGET_FILE:midigenesis>
         "${CMAKE_CURRENT_BINARY_DIR}/mg5331_refused")
set_tests_properties(backlog.mg_5331.ac01_refused_plans PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "mgl_lint_cli_check refused: OK")
add_test(NAME backlog.mg_5331.ac02_listed_once COMMAND mg_core_tests mgl_lint_cli_check once)
set_tests_properties(backlog.mg_5331.ac02_listed_once PROPERTIES TIMEOUT 60 PASS_REGULAR_EXPRESSION "mgl_lint_cli_check once: OK")
if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws_mcp AND TARGET mg_workspace_qt)
    mg_test_program(mg_qt_tests grant_merge_branch "${CMAKE_CURRENT_SOURCE_DIR}/mcp/grant_merge_branch_test.cpp")
    target_link_libraries(grant_merge_branch PRIVATE mg_core mg_workspace_qt Qt6::Test Qt6::Core)
    target_compile_definitions(grant_merge_branch PRIVATE MG_WS_MCP_EXE="$<TARGET_FILE:midigenesis_ws_mcp>")
    set_target_properties(grant_merge_branch PROPERTIES AUTOMOC ON)
    mg_apply_flags(grant_merge_branch)
    add_dependencies(grant_merge_branch midigenesis_ws_mcp)
    add_test(NAME backlog.cap_0255.ac03_grant_refuses_missing_or_pathlike_branch COMMAND mg_qt_tests grant_merge_branch)
    set_tests_properties(backlog.cap_0255.ac03_grant_refuses_missing_or_pathlike_branch PROPERTIES TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-4384 (specs/4384-mg-4384-mcp-server-refuses-damaged-song): the real midigenesis_ws_mcp with a grant refuses every
# song-writing tool on a damaged song with midigenesis_ws's code and words, reading still works and says so, no byte of
# the database changes. Planted faults: spec-handover/planted-4384-*.patch (applied for a run, reverted after).
if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws_mcp AND TARGET midigenesis_ws AND TARGET mg_workspace_qt)
    mg_test_program(mg_qt_tests mcp_damaged_song "${CMAKE_CURRENT_SOURCE_DIR}/mcp/mcp_damaged_song_test.cpp")
    target_link_libraries(mcp_damaged_song PRIVATE mg_core mg_workspace_qt Qt6::Test Qt6::Core Qt6::Sql)
    target_compile_definitions(mcp_damaged_song PRIVATE MG_WS_MCP_EXE="$<TARGET_FILE:midigenesis_ws_mcp>"
                                                        MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>")
    set_target_properties(mcp_damaged_song PROPERTIES AUTOMOC ON)
    mg_apply_flags(mcp_damaged_song)
    add_dependencies(mcp_damaged_song midigenesis_ws_mcp midigenesis_ws)
    foreach(_mg4384 IN ITEMS "ac01_propose_refused;proposeRefused;propose" "ac01_merge_refused;mergeRefused;merge"
                             "ac02_reading_names_damage;readingNamesDamage;reading" "fr003_recheck_before_write;recheckBeforeWrite;recheck"
                             "fr007_undamaged_unchanged;undamagedUnchanged;intact" "fr001_history_damage_refused;historyDamageRefused;history")
        list(GET _mg4384 0 _name)
        list(GET _mg4384 1 _slot)
        list(GET _mg4384 2 _word)
        add_test(NAME backlog.mg_4384.${_name} COMMAND mg_qt_tests mcp_damaged_song ${_slot})
        set_tests_properties(backlog.mg_4384.${_name} PROPERTIES TIMEOUT 300
            PASS_REGULAR_EXPRESSION "mcp_damaged_song: OK ${_word} "
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
endif()

# MG-1711 (specs/1711-mg-1711-mcp-and-role-tools-operator-interact): the song workspace host leaves song.propose and
# song.compose_draft out of tools/list without the propose grant (still refused when called); planted: rule skipped.
mg_test_program(mg_core_tests ws_host_listing_check core_standalone/ws_host_listing_check.cpp)
target_link_libraries(ws_host_listing_check PRIVATE mg_mcp)
mg_apply_flags(ws_host_listing_check)
add_test(NAME backlog.cap_0256.ac01_hide_propose_tool_without_grant COMMAND mg_core_tests ws_host_listing_check hide)
set_tests_properties(backlog.cap_0256.ac01_hide_propose_tool_without_grant PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "ws_host_listing_check: OK hide \\(propose tools unlisted without the grant, listed with it\\)")
add_test(NAME backlog.cap_0256.ac01_hide_propose_tool_without_grant_planted COMMAND mg_core_tests ws_host_listing_check hide-planted)
set_tests_properties(backlog.cap_0256.ac01_hide_propose_tool_without_grant_planted PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "ws_host_listing_check: OK planted \\(hide-planted caught: song.propose listed without the propose grant\\)")

# MG-1713 (specs/1713-mg-1713-mcp-and-role-tools-operator-present): a tool error message appears once (AC-1), a refused
# proposal on the song workspace host names --grant-propose (AC-4; planted: host without the hint), and
# midigenesis_ws_mcp names an option given no value and exits 2 (AC-3; needs the Qt host).
mg_test_program(mg_core_tests ws_host_messages_check core_standalone/ws_host_messages_check.cpp)
target_link_libraries(ws_host_messages_check PRIVATE mg_mcp)
mg_apply_flags(ws_host_messages_check)
add_test(NAME backlog.cap_0258.ac01_tool_error_message_once COMMAND mg_core_tests ws_host_messages_check error-once)
set_tests_properties(backlog.cap_0258.ac01_tool_error_message_once PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "ws_host_messages_check: OK error-once \\(one message, issue lines kept\\)")
add_test(NAME backlog.cap_0258.ac04_refusal_names_grant_propose COMMAND mg_core_tests ws_host_messages_check refusal-hint)
set_tests_properties(backlog.cap_0258.ac04_refusal_names_grant_propose PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "ws_host_messages_check: OK refusal-hint \\(names --grant-propose and candidate.write\\)")
add_test(NAME backlog.cap_0258.ac04_refusal_names_grant_propose_planted COMMAND mg_core_tests ws_host_messages_check refusal-hint-planted)
set_tests_properties(backlog.cap_0258.ac04_refusal_names_grant_propose_planted PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "ws_host_messages_check: OK planted \\(refusal-hint-planted caught: the refusal does not name --grant-propose\\)")
if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws_mcp)
    mg_test_program(mg_core_tests ws_mcp_option_value_check "${CMAKE_CURRENT_SOURCE_DIR}/scripts/ws_mcp_option_value_check.cpp")
    target_link_libraries(ws_mcp_option_value_check PRIVATE mg_test_harness)
    mg_apply_flags(ws_mcp_option_value_check)
    add_test(NAME backlog.cap_0258.ac03_ws_mcp_option_needs_value COMMAND mg_core_tests ws_mcp_option_value_check $<TARGET_FILE:midigenesis_ws_mcp>)
    set_tests_properties(backlog.cap_0258.ac03_ws_mcp_option_needs_value PROPERTIES TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins"
        PASS_REGULAR_EXPRESSION "ws_mcp_option_value_check: OK \\(4 of 4 missing values named, exit 2\\)")
endif()

# MG-1951 (specs/1951-mg-1951-mcp-and-role-tools-system-create): server/discover and tools/list carry ttlMs and
# cacheScope on 2026-07-28 (the song workspace host's list private), none on 2025-11-25; planted: hints stripped.
mg_test_program(mg_core_tests discovery_cache_hints_check core_standalone/discovery_cache_hints_check.cpp)
target_link_libraries(discovery_cache_hints_check PRIVATE mg_mcp)
mg_apply_flags(discovery_cache_hints_check)
add_test(NAME mcp.discovery_cache_hints COMMAND mg_core_tests discovery_cache_hints_check hints)
set_tests_properties(mcp.discovery_cache_hints PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "discovery_cache_hints_check: OK hints \\(discover and tools/list carry ttlMs and cacheScope; legacy none\\)")
add_test(NAME mcp.discovery_cache_hints_planted COMMAND mg_core_tests discovery_cache_hints_check hints-planted)
set_tests_properties(mcp.discovery_cache_hints_planted PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "discovery_cache_hints_check: OK planted \\(hints-planted caught: tools/list has no cache hints\\)")

# MG-3351 (SC-002): arrangement.apply never changes a locked part's mute or program; the unlocked part's are applied.
mg_test_program(mg_core_tests protected_track_mix_mcp_check mcp/protected_track_mix_check.cpp)
target_link_libraries(protected_track_mix_mcp_check PRIVATE mg_mcp)
mg_apply_flags(protected_track_mix_mcp_check)
add_test(NAME mcp.protected_track_mix COMMAND mg_core_tests protected_track_mix_mcp_check)
set_tests_properties(mcp.protected_track_mix PROPERTIES PASS_REGULAR_EXPRESSION "protected_track_mix_mcp_check: OK" TIMEOUT 300)
