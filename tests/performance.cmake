# Studio 2.0 performance and large projects (MG-542..). Included from tests/CMakeLists.txt.
# Measurement tools are evidence tools run natively by hand; CTest runs smoke passes and checks reports only (no timing
# claims from CTest).

# MG-852: the report checkers (MG-542, MG-544, MG-545, MG-546, MG-548, MG-550) and the MG-551 gate checks are
# mg_repo_check subcommands; their checker/record tests are registered in tests/repo_check/batches/r6-276.cmake under
# the same names (parity record tests/repo_check/parity/r6-276.json). The smoke tests below run the benchmarks and then
# the subcommand with --smoke.

# MG-543: stress-case catalogue (Qt-free, every preset): counts, recorded fingerprints, bounds, SMF re-import.
mg_test_program(mg_core_tests stress_fixtures_check core_standalone/stress_fixtures_check.cpp)
target_link_libraries(stress_fixtures_check PRIVATE mg_core)
mg_apply_flags(stress_fixtures_check)
add_test(NAME core.stress_fixtures COMMAND mg_core_tests stress_fixtures_check)
set_tests_properties(core.stress_fixtures PROPERTIES PASS_REGULAR_EXPRESSION "stress_fixtures_check: OK" TIMEOUT 1200)
# MG-551 follow-up: a 1,000,000-note .mgproj imports (optimized builds) within the documented project JSON bounds,
# and hostile project files (element bomb, nesting bomb, oversized file) are still refused. Its large temp files go in
# a temp folder of its own per run (chore 2026-12-05; project_large_import_check.cpp makes a unique name), and it has
# no time limit, so it runs beside other tests (RUN_SERIAL removed 2026-12-20).
mg_test_program(mg_core_tests project_large_import_check core_standalone/project_large_import_check.cpp)
target_link_libraries(project_large_import_check PRIVATE mg_core)
mg_apply_flags(project_large_import_check)
add_test(NAME core.project_large_import COMMAND mg_core_tests project_large_import_check)
set_tests_properties(core.project_large_import PROPERTIES PASS_REGULAR_EXPRESSION "project_large_import_check: OK" TIMEOUT 1200
    RUN_SERIAL TRUE)  # MG-4922: its refused file has 38 million values, about 2 to 4 GB of memory (estimate, not measured yet)
# MG-551 follow-up ("Optimize 1M-note path"): the faster validation, envelope id check and in-place score reading give
# the same results as before; notes1m timing smoke bounds in optimized builds only. Kept RUN_SERIAL: it fails when
# validating 1M notes takes over 1.5 s or a one-note rebuild over 250 ms (large_song_path_check.cpp), and other tests
# running beside it take the CPU it is timing.
mg_test_program(mg_core_tests large_song_path_check core_standalone/large_song_path_check.cpp)
target_link_libraries(large_song_path_check PRIVATE mg_core)
mg_apply_flags(large_song_path_check)
add_test(NAME core.large_song_path COMMAND mg_core_tests large_song_path_check)
set_tests_properties(core.large_song_path PROPERTIES PASS_REGULAR_EXPRESSION "large_song_path_check: OK" TIMEOUT 600 RUN_SERIAL TRUE)
# MG-2500 (extends MG-430): one-note edits of the active track on notes1m rebuild the scene taking over the 6 other
# tracks; optimised builds also require the active p95 below the full rebuild's and below 250 ms. RUN_SERIAL (timings).
mg_test_program(mg_core_tests mg2500_active_track_edit_check core_standalone/mg2500_active_track_edit_check.cpp)
target_link_libraries(mg2500_active_track_edit_check PRIVATE mg_core)
mg_apply_flags(mg2500_active_track_edit_check)
add_test(NAME backlog.r8_227.ac01 COMMAND mg_core_tests mg2500_active_track_edit_check)
set_tests_properties(backlog.r8_227.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2500_active_track_edit_check: OK" TIMEOUT 900 RUN_SERIAL TRUE)
if(WIN32)
    mg_test_program(mg_core_tests stress_fixture_tool tools/stress_fixture_tool.cpp)
    target_link_libraries(stress_fixture_tool PRIVATE mg_core psapi)
    mg_apply_flags(stress_fixture_tool)
    add_test(NAME perf.stress_fixture_tool_list COMMAND mg_core_tests stress_fixture_tool list)
    set_tests_properties(perf.stress_fixture_tool_list PROPERTIES PASS_REGULAR_EXPRESSION "notes1m +seed 543999 notes 1000000 bars 160 tracks 300000 80000 200000 100000 50000 120000 150000" TIMEOUT 120)
    add_test(NAME perf.stress_fixture_tool_write
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_core_tests>" "-DPROGRAM=stress_fixture_tool" "-DOUT=${CMAKE_CURRENT_BINARY_DIR}/stress_song160_$<CONFIG>.mid"
                     -P "${CMAKE_CURRENT_SOURCE_DIR}/perf/stress_fixture_write.cmake")
    set_tests_properties(perf.stress_fixture_tool_write PROPERTIES PASS_REGULAR_EXPRESSION "stress_fixture_tool write: OK" TIMEOUT 300)
endif()

# MG-542: studio journeys baseline tool (paint, edit, save, open, generate, playback); smoke pass with 1 warm-up and
# 3 repetitions on the offscreen platform, then the checker on its report.
# The six perf.*_smoke tests below stay RUN_SERIAL: each one times the studio or the workspace database on this
# machine and writes those times into its report (studio_baseline also records how busy the machine was), so other
# tests running beside it would distort what it measures. Their own files are separate (one report per test, a fresh
# QTemporaryDir per run) and the --smoke checks have no speed limit; if noisy smoke numbers are acceptable, the
# studio-window ones could take RESOURCE_LOCK qt-offscreen instead.
if(MIDIGENESIS_BUILD_QT AND TARGET mg_gui)
    mg_test_program(mg_studio_tests studio_baseline tools/studio_baseline.cpp)
    target_link_libraries(studio_baseline PRIVATE mg_gui Qt6::Widgets)  # memory counters through mg_platform (chore C47a)
    target_compile_definitions(studio_baseline PRIVATE MG_BUILD_CONFIG=$<CONFIG>)
    mg_apply_flags(studio_baseline)
    add_test(NAME perf.studio_baseline_smoke
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_studio_tests>" "-DPROGRAM=studio_baseline"
                     "-DOUT=${CMAKE_CURRENT_BINARY_DIR}/studio_baseline_smoke_$<CONFIG>.json"
                     "-DCHECK=$<TARGET_FILE:mg_repo_check>" "-DSUB=perf-baseline" "-DROOT=${PROJECT_SOURCE_DIR}"
                     -P "${CMAKE_CURRENT_SOURCE_DIR}/perf/studio_baseline_smoke.cmake")
    set_tests_properties(perf.studio_baseline_smoke PROPERTIES PASS_REGULAR_EXPRESSION "studio_baseline smoke: OK" TIMEOUT 900
        RUN_SERIAL TRUE
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2561 (schema v2): edit_growth memory samples (ac01, a bounded real run plus planted reports) and the withheld claim
    # on a loaded host (ac02, planted reports). Structure only, no timing.
    foreach(_mg_2561_ac ac01 ac02)
        add_test(NAME backlog.r8_288.${_mg_2561_ac}
                 COMMAND ${CMAKE_COMMAND} -DMODE=${_mg_2561_ac} "-DEXE=$<TARGET_FILE:mg_studio_tests>"
                         "-DCHECK=$<TARGET_FILE:mg_repo_check>" "-DROOT=${PROJECT_SOURCE_DIR}"
                         "-DFIX=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/perf" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/edit_growth_${_mg_2561_ac}"
                         -P "${CMAKE_CURRENT_SOURCE_DIR}/perf/edit_growth_check.cmake")
        set_tests_properties(backlog.r8_288.${_mg_2561_ac} PROPERTIES PASS_REGULAR_EXPRESSION "edit_growth_check ${_mg_2561_ac}: OK"
            TIMEOUT 300
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-544: frame budget under scroll/zoom/overlay (raster and, where a context exists, OpenGL); smoke on song160.
    mg_test_program(mg_studio_tests frame_budget_bench tools/frame_budget_bench.cpp)
    target_link_libraries(frame_budget_bench PRIVATE mg_gui Qt6::Widgets)
    target_compile_definitions(frame_budget_bench PRIVATE MG_BUILD_CONFIG=$<CONFIG>)
    mg_apply_flags(frame_budget_bench)
    add_test(NAME perf.frame_budget_smoke
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_studio_tests>" "-DPROGRAM=frame_budget_bench"
                     "-DOUT=${CMAKE_CURRENT_BINARY_DIR}/frame_budget_smoke_$<CONFIG>.json"
                     "-DCHECK=$<TARGET_FILE:mg_repo_check>" "-DSUB=frame-budget" "-DROOT=${PROJECT_SOURCE_DIR}"
                     -P "${CMAKE_CURRENT_SOURCE_DIR}/perf/frame_budget_smoke.cmake")
    set_tests_properties(perf.frame_budget_smoke PROPERTIES PASS_REGULAR_EXPRESSION "frame_budget smoke: OK" TIMEOUT 900
        RUN_SERIAL TRUE
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3081: zooming notes100k in the real studio window, frame time p95 at most 33 ms (five runs, all printed).
    mg_test_program(mg_studio_tests zoom_frame_budget_check tools/zoom_frame_budget_check.cpp)
    target_link_libraries(zoom_frame_budget_check PRIVATE mg_gui Qt6::Widgets)
    mg_apply_flags(zoom_frame_budget_check)
    add_test(NAME gui.zoom_frame_budget COMMAND mg_studio_tests zoom_frame_budget_check)
    set_tests_properties(gui.zoom_frame_budget PROPERTIES PASS_REGULAR_EXPRESSION "zoom_frame_budget: OK" TIMEOUT 600
        RUN_SERIAL TRUE
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3081 SC-002: the check itself fails for a zoom step that is left out and for frames that are too slow.
    foreach(_mg3081_plant "skip|a zoom step did not change the zoom" "slow|every run missed the target")
        string(REPLACE "|" ";" _mg3081_plant "${_mg3081_plant}")
        list(GET _mg3081_plant 0 _mg3081_name)
        list(GET _mg3081_plant 1 _mg3081_words)
        set(_mg3081_only "")
        if(_mg3081_name STREQUAL "slow")  # the target is judged in optimised builds only
            set(_mg3081_only CONFIGURATIONS Release RelWithDebInfo MinSizeRel)
        endif()
        add_test(NAME gui.zoom_frame_budget_planted_${_mg3081_name} ${_mg3081_only}
                 COMMAND mg_studio_tests zoom_frame_budget_check --planted ${_mg3081_name})
        set_tests_properties(gui.zoom_frame_budget_planted_${_mg3081_name} PROPERTIES PASS_REGULAR_EXPRESSION "FAILED: ${_mg3081_words}" TIMEOUT 600
            RUN_SERIAL TRUE
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-545: interaction latency through real mouse events on a durable workspace; smoke on song160.
    mg_test_program(mg_studio_tests interaction_latency_bench tools/interaction_latency_bench.cpp)
    target_link_libraries(interaction_latency_bench PRIVATE mg_gui Qt6::Widgets)
    target_compile_definitions(interaction_latency_bench PRIVATE MG_BUILD_CONFIG=$<CONFIG>)
    mg_apply_flags(interaction_latency_bench)
    add_test(NAME perf.interaction_latency_smoke
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_studio_tests>" "-DPROGRAM=interaction_latency_bench"
                     "-DOUT=${CMAKE_CURRENT_BINARY_DIR}/interaction_latency_smoke_$<CONFIG>.json"
                     "-DCHECK=$<TARGET_FILE:mg_repo_check>" "-DSUB=interaction-latency" "-DROOT=${PROJECT_SOURCE_DIR}"
                     -P "${CMAKE_CURRENT_SOURCE_DIR}/perf/interaction_latency_smoke.cmake")
    set_tests_properties(perf.interaction_latency_smoke PROPERTIES PASS_REGULAR_EXPRESSION "interaction_latency smoke: OK" TIMEOUT 900
        RUN_SERIAL TRUE
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3803: input event to shown frame, apart from paint and audio; the check judges structure, never speed.
    mg_test_program(mg_studio_tests input_frame_bench tools/input_frame_bench.cpp)
    target_link_libraries(input_frame_bench PRIVATE mg_gui Qt6::Widgets)
    target_compile_definitions(input_frame_bench PRIVATE MG_BUILD_CONFIG=$<CONFIG>)
    mg_apply_flags(input_frame_bench)
    add_test(NAME backlog.cap_0315.ac02_input_to_frame_latency
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_studio_tests>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/input_frame_$<CONFIG>"
                     -P "${CMAKE_CURRENT_SOURCE_DIR}/perf/input_frame_check.cmake")
    set_tests_properties(backlog.cap_0315.ac02_input_to_frame_latency PROPERTIES PASS_REGULAR_EXPRESSION "input frame check: OK"
        TIMEOUT 900 RUN_SERIAL TRUE
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3804: round-trip loopback latency, jitter and device path; without a device the report says not measured.
    mg_test_program(mg_studio_tests loopback_latency_bench tools/loopback_latency_bench.cpp)
    target_link_libraries(loopback_latency_bench PRIVATE mg_gui)
    mg_apply_flags(loopback_latency_bench)
    add_test(NAME backlog.cap_0315.ac04_loopback_latency_jitter
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_studio_tests>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/loopback_latency_$<CONFIG>"
                     -P "${CMAKE_CURRENT_SOURCE_DIR}/perf/loopback_latency_check.cmake")
    set_tests_properties(backlog.cap_0315.ac04_loopback_latency_jitter PROPERTIES PASS_REGULAR_EXPRESSION "loopback latency check: OK"
        TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-546: workspace database scale (Qt Core + Qt Sql through mg_workspace_qt); smoke with 60/120 versions.
    mg_test_program(mg_qt_tests workspace_scale_bench tools/workspace_scale_bench.cpp)
    target_link_libraries(workspace_scale_bench PRIVATE mg_workspace_qt mg_core Qt6::Sql)
    target_compile_definitions(workspace_scale_bench PRIVATE MG_BUILD_CONFIG=$<CONFIG>)
    mg_apply_flags(workspace_scale_bench)
    add_test(NAME perf.workspace_scale_smoke
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_qt_tests>" "-DPROGRAM=workspace_scale_bench"
                     "-DOUT=${CMAKE_CURRENT_BINARY_DIR}/workspace_scale_smoke_$<CONFIG>.json"
                     "-DCHECK=$<TARGET_FILE:mg_repo_check>" "-DSUB=workspace-scale" "-DROOT=${PROJECT_SOURCE_DIR}"
                     -P "${CMAKE_CURRENT_SOURCE_DIR}/perf/workspace_scale_smoke.cmake")
    set_tests_properties(perf.workspace_scale_smoke PROPERTIES PASS_REGULAR_EXPRESSION "workspace_scale smoke: OK" TIMEOUT 900
        RUN_SERIAL TRUE ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-550: startup/resume latency (open, open after an unclean session, .mgproj, SMF and archive import).
    mg_test_program(mg_studio_tests startup_resume_bench tools/startup_resume_bench.cpp)
    target_link_libraries(startup_resume_bench PRIVATE mg_gui Qt6::Widgets)
    target_compile_definitions(startup_resume_bench PRIVATE MG_BUILD_CONFIG=$<CONFIG>)
    mg_apply_flags(startup_resume_bench)
    # perf.startup_resume_checker and perf.startup_resume_record: tests/repo_check/batches/r6-276.cmake (MG-852).
    add_test(NAME perf.startup_resume_smoke
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_studio_tests>" "-DPROGRAM=startup_resume_bench"
                     "-DOUT=${CMAKE_CURRENT_BINARY_DIR}/startup_resume_smoke_$<CONFIG>.json"
                     "-DCHECK=$<TARGET_FILE:mg_repo_check>" "-DSUB=startup-resume" "-DROOT=${PROJECT_SOURCE_DIR}"
                     -P "${CMAKE_CURRENT_SOURCE_DIR}/perf/startup_resume_smoke.cmake")
    set_tests_properties(perf.startup_resume_smoke PROPERTIES PASS_REGULAR_EXPRESSION "startup_resume smoke: OK" TIMEOUT 900
        RUN_SERIAL TRUE
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-548: memory budgets (song copies, scene, workspace versions, legacy history with and without the cap, audio).
    mg_test_program(mg_studio_tests memory_budget_bench tools/memory_budget_bench.cpp)
    target_link_libraries(memory_budget_bench PRIVATE mg_gui Qt6::Widgets)
    target_compile_definitions(memory_budget_bench PRIVATE MG_BUILD_CONFIG=$<CONFIG>)
    mg_apply_flags(memory_budget_bench)
    # perf.memory_budget_checker and perf.memory_budget_record: tests/repo_check/batches/r6-276.cmake (MG-852).
    add_test(NAME perf.memory_budget_smoke
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_studio_tests>" "-DPROGRAM=memory_budget_bench"
                     "-DOUT=${CMAKE_CURRENT_BINARY_DIR}/memory_budget_smoke_$<CONFIG>.json"
                     "-DCHECK=$<TARGET_FILE:mg_repo_check>" "-DSUB=memory-budget" "-DROOT=${PROJECT_SOURCE_DIR}"
                     -P "${CMAKE_CURRENT_SOURCE_DIR}/perf/memory_budget_smoke.cmake")
    set_tests_properties(perf.memory_budget_smoke PROPERTIES PASS_REGULAR_EXPRESSION "memory_budget smoke: OK" TIMEOUT 900
        RUN_SERIAL TRUE
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-551: performance gate. The benchmarks themselves run through cmake/perf_gate.cmake (MG-864; tens of minutes),
# never in CTest; perf.performance_gate_checker, perf.performance_gate_record and perf.performance_gate_rerun_record
# (gate rules on fixtures and the recorded gate runs of the baseline host) are in tests/repo_check/batches/r6-276.cmake.
