# Round 3 performance and large projects (MG-542..). Included from tests/CMakeLists.txt.
# Measurement tools are evidence tools run natively by hand; CTest runs smoke passes and checks reports only (no timing
# claims from CTest).

find_package(Python3 3.10 COMPONENTS Interpreter)

# MG-542: report checker self-test (valid fixture accepted; missing journey, inconsistent statistics, missing metadata,
# personal path rejected; Debug rejected as a baseline) and the recorded Release baseline of this host.
if(Python3_EXECUTABLE)
    add_test(NAME perf.studio_baseline_checker
             COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/perf_baseline_check.py"
                     --selftest "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/perf")
    set_tests_properties(perf.studio_baseline_checker PROPERTIES PASS_REGULAR_EXPRESSION "perf_baseline_check: selftest OK cases=12" TIMEOUT 120)
    add_test(NAME perf.studio_baseline_record
             COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/perf_baseline_check.py"
                     "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-542/baseline-run1.json"
                     "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-542/baseline-run2.json" --baseline)
    set_tests_properties(perf.studio_baseline_record PROPERTIES PASS_REGULAR_EXPRESSION "perf_baseline_check: OK n=2" TIMEOUT 120)
    # MG-544: frame-budget report checker (fixtures) and the recorded native report of this host.
    add_test(NAME perf.frame_budget_checker
             COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/frame_budget_check.py" --selftest "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/perf")
    set_tests_properties(perf.frame_budget_checker PROPERTIES PASS_REGULAR_EXPRESSION "frame_budget_check: selftest OK cases=10" TIMEOUT 120)
    add_test(NAME perf.frame_budget_record
             COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/frame_budget_check.py"
                     "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-544/frame-budget.json" --record)
    set_tests_properties(perf.frame_budget_record PROPERTIES PASS_REGULAR_EXPRESSION "frame_budget_check: OK rows=18" TIMEOUT 120)
    # MG-545: interaction-latency report checker (fixtures) and the recorded native report of this host.
    add_test(NAME perf.interaction_latency_checker
             COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/interaction_latency_check.py" --selftest "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/perf")
    set_tests_properties(perf.interaction_latency_checker PROPERTIES PASS_REGULAR_EXPRESSION "interaction_latency_check: selftest OK cases=18" TIMEOUT 120)
    # MG-547 drag-release fix: the recorded report after the fix (schema v2, store_ui_block rows).
    add_test(NAME perf.interaction_latency_fix_record
             COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/interaction_latency_check.py"
                     "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-545/fix-after.json" --record)
    set_tests_properties(perf.interaction_latency_fix_record PROPERTIES PASS_REGULAR_EXPRESSION "interaction_latency_check: OK rows=18" TIMEOUT 120)
    add_test(NAME perf.interaction_latency_record
             COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/interaction_latency_check.py"
                     "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-545/latency.json" --record)
    set_tests_properties(perf.interaction_latency_record PROPERTIES PASS_REGULAR_EXPRESSION "interaction_latency_check: OK rows=15" TIMEOUT 120)
    # MG-546: workspace-scale report checker (fixtures) and the recorded native report of this host.
    add_test(NAME perf.workspace_scale_checker
             COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/workspace_scale_check.py" --selftest "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/perf")
    set_tests_properties(perf.workspace_scale_checker PROPERTIES PASS_REGULAR_EXPRESSION "workspace_scale_check: selftest OK cases=10" TIMEOUT 120)
    add_test(NAME perf.workspace_scale_record
             COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/workspace_scale_check.py"
                     "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-546/scale.json" --record)
    set_tests_properties(perf.workspace_scale_record PROPERTIES PASS_REGULAR_EXPRESSION "workspace_scale_check: OK sizes=2 plans=[0-9]+" TIMEOUT 120)
endif()

# MG-543: stress-case catalogue (Qt-free, every preset): counts, recorded fingerprints, bounds, SMF re-import.
mg_test_program(mg_core_tests stress_fixtures_check core_standalone/stress_fixtures_check.cpp)
target_link_libraries(stress_fixtures_check PRIVATE mg_core)
mg_apply_flags(stress_fixtures_check)
add_test(NAME core.stress_fixtures COMMAND mg_core_tests stress_fixtures_check)
set_tests_properties(core.stress_fixtures PROPERTIES PASS_REGULAR_EXPRESSION "stress_fixtures_check: OK" TIMEOUT 1200)
# MG-551 follow-up: a 1,000,000-note .mgproj imports (optimized builds) within the documented project JSON bounds,
# and hostile project files (element bomb, nesting bomb, oversized file) are still refused. Large temp files: serial.
mg_test_program(mg_core_tests project_large_import_check core_standalone/project_large_import_check.cpp)
target_link_libraries(project_large_import_check PRIVATE mg_core)
mg_apply_flags(project_large_import_check)
add_test(NAME core.project_large_import COMMAND mg_core_tests project_large_import_check)
set_tests_properties(core.project_large_import PROPERTIES PASS_REGULAR_EXPRESSION "project_large_import_check: OK" TIMEOUT 1200 RUN_SERIAL TRUE)
# MG-551 follow-up ("Optimize 1M-note path"): the faster validation, envelope id check and in-place score reading give
# the same results as before; notes1m timing smoke bounds in optimized builds only (serial: timing).
mg_test_program(mg_core_tests large_song_path_check core_standalone/large_song_path_check.cpp)
target_link_libraries(large_song_path_check PRIVATE mg_core)
mg_apply_flags(large_song_path_check)
add_test(NAME core.large_song_path COMMAND mg_core_tests large_song_path_check)
set_tests_properties(core.large_song_path PROPERTIES PASS_REGULAR_EXPRESSION "large_song_path_check: OK" TIMEOUT 600 RUN_SERIAL TRUE)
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
if(MIDIGENESIS_BUILD_QT AND TARGET mg_gui)
    mg_test_program(mg_studio_tests studio_baseline tools/studio_baseline.cpp)
    target_link_libraries(studio_baseline PRIVATE mg_gui Qt6::Widgets psapi)
    target_compile_definitions(studio_baseline PRIVATE MG_BUILD_CONFIG=$<CONFIG>)
    mg_apply_flags(studio_baseline)
    if(Python3_EXECUTABLE)
        add_test(NAME perf.studio_baseline_smoke
                 COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_studio_tests>" "-DPROGRAM=studio_baseline"
                         "-DOUT=${CMAKE_CURRENT_BINARY_DIR}/studio_baseline_smoke_$<CONFIG>.json"
                         "-DPY=${Python3_EXECUTABLE}" "-DCHECK=${PROJECT_SOURCE_DIR}/scripts/perf_baseline_check.py"
                         -P "${CMAKE_CURRENT_SOURCE_DIR}/perf/studio_baseline_smoke.cmake")
        set_tests_properties(perf.studio_baseline_smoke PROPERTIES PASS_REGULAR_EXPRESSION "studio_baseline smoke: OK" TIMEOUT 900
            RUN_SERIAL TRUE
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endif()
    # MG-544: frame budget under scroll/zoom/overlay (raster and, where a context exists, OpenGL); smoke on song160.
    mg_test_program(mg_studio_tests frame_budget_bench tools/frame_budget_bench.cpp)
    target_link_libraries(frame_budget_bench PRIVATE mg_gui Qt6::Widgets)
    target_compile_definitions(frame_budget_bench PRIVATE MG_BUILD_CONFIG=$<CONFIG>)
    mg_apply_flags(frame_budget_bench)
    if(Python3_EXECUTABLE)
        add_test(NAME perf.frame_budget_smoke
                 COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_studio_tests>" "-DPROGRAM=frame_budget_bench"
                         "-DOUT=${CMAKE_CURRENT_BINARY_DIR}/frame_budget_smoke_$<CONFIG>.json"
                         "-DPY=${Python3_EXECUTABLE}" "-DCHECK=${PROJECT_SOURCE_DIR}/scripts/frame_budget_check.py"
                         -P "${CMAKE_CURRENT_SOURCE_DIR}/perf/frame_budget_smoke.cmake")
        set_tests_properties(perf.frame_budget_smoke PROPERTIES PASS_REGULAR_EXPRESSION "frame_budget smoke: OK" TIMEOUT 900
            RUN_SERIAL TRUE
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endif()
    # MG-545: interaction latency through real mouse events on a durable workspace; smoke on song160.
    mg_test_program(mg_studio_tests interaction_latency_bench tools/interaction_latency_bench.cpp)
    target_link_libraries(interaction_latency_bench PRIVATE mg_gui Qt6::Widgets)
    target_compile_definitions(interaction_latency_bench PRIVATE MG_BUILD_CONFIG=$<CONFIG>)
    mg_apply_flags(interaction_latency_bench)
    if(Python3_EXECUTABLE)
        add_test(NAME perf.interaction_latency_smoke
                 COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_studio_tests>" "-DPROGRAM=interaction_latency_bench"
                         "-DOUT=${CMAKE_CURRENT_BINARY_DIR}/interaction_latency_smoke_$<CONFIG>.json"
                         "-DPY=${Python3_EXECUTABLE}" "-DCHECK=${PROJECT_SOURCE_DIR}/scripts/interaction_latency_check.py"
                         -P "${CMAKE_CURRENT_SOURCE_DIR}/perf/interaction_latency_smoke.cmake")
        set_tests_properties(perf.interaction_latency_smoke PROPERTIES PASS_REGULAR_EXPRESSION "interaction_latency smoke: OK" TIMEOUT 900
            RUN_SERIAL TRUE
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endif()
    # MG-546: workspace database scale (Qt Core + Qt Sql through mg_workspace_qt); smoke with 60/120 versions.
    mg_test_program(mg_qt_tests workspace_scale_bench tools/workspace_scale_bench.cpp)
    target_link_libraries(workspace_scale_bench PRIVATE mg_workspace_qt mg_core Qt6::Sql psapi)
    target_compile_definitions(workspace_scale_bench PRIVATE MG_BUILD_CONFIG=$<CONFIG>)
    mg_apply_flags(workspace_scale_bench)
    if(Python3_EXECUTABLE)
        add_test(NAME perf.workspace_scale_smoke
                 COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_qt_tests>" "-DPROGRAM=workspace_scale_bench"
                         "-DOUT=${CMAKE_CURRENT_BINARY_DIR}/workspace_scale_smoke_$<CONFIG>.json"
                         "-DPY=${Python3_EXECUTABLE}" "-DCHECK=${PROJECT_SOURCE_DIR}/scripts/workspace_scale_check.py"
                         -P "${CMAKE_CURRENT_SOURCE_DIR}/perf/workspace_scale_smoke.cmake")
        set_tests_properties(perf.workspace_scale_smoke PROPERTIES PASS_REGULAR_EXPRESSION "workspace_scale smoke: OK" TIMEOUT 900
            RUN_SERIAL TRUE ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endif()
    # MG-550: startup/resume latency (open, open after an unclean session, .mgproj, SMF and archive import).
    mg_test_program(mg_studio_tests startup_resume_bench tools/startup_resume_bench.cpp)
    target_link_libraries(startup_resume_bench PRIVATE mg_gui Qt6::Widgets)
    target_compile_definitions(startup_resume_bench PRIVATE MG_BUILD_CONFIG=$<CONFIG>)
    mg_apply_flags(startup_resume_bench)
    if(Python3_EXECUTABLE)
        add_test(NAME perf.startup_resume_checker
                 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/startup_resume_check.py" --selftest "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/perf")
        set_tests_properties(perf.startup_resume_checker PROPERTIES PASS_REGULAR_EXPRESSION "startup_resume_check: selftest OK cases=10" TIMEOUT 120)
        add_test(NAME perf.startup_resume_record
                 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/startup_resume_check.py"
                         "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-550/startup.json" --record)
        set_tests_properties(perf.startup_resume_record PROPERTIES PASS_REGULAR_EXPRESSION "startup_resume_check: OK rows=15" TIMEOUT 120)
        add_test(NAME perf.startup_resume_smoke
                 COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_studio_tests>" "-DPROGRAM=startup_resume_bench"
                         "-DOUT=${CMAKE_CURRENT_BINARY_DIR}/startup_resume_smoke_$<CONFIG>.json"
                         "-DPY=${Python3_EXECUTABLE}" "-DCHECK=${PROJECT_SOURCE_DIR}/scripts/startup_resume_check.py"
                         -P "${CMAKE_CURRENT_SOURCE_DIR}/perf/startup_resume_smoke.cmake")
        set_tests_properties(perf.startup_resume_smoke PROPERTIES PASS_REGULAR_EXPRESSION "startup_resume smoke: OK" TIMEOUT 900
            RUN_SERIAL TRUE
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endif()
    # MG-548: memory budgets (song copies, scene, workspace versions, legacy history with and without the cap, audio).
    mg_test_program(mg_studio_tests memory_budget_bench tools/memory_budget_bench.cpp)
    target_link_libraries(memory_budget_bench PRIVATE mg_gui Qt6::Widgets psapi)
    target_compile_definitions(memory_budget_bench PRIVATE MG_BUILD_CONFIG=$<CONFIG>)
    mg_apply_flags(memory_budget_bench)
    if(Python3_EXECUTABLE)
        add_test(NAME perf.memory_budget_checker
                 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/memory_budget_check.py" --selftest "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/perf")
        set_tests_properties(perf.memory_budget_checker PROPERTIES PASS_REGULAR_EXPRESSION "memory_budget_check: selftest OK cases=8" TIMEOUT 120)
        add_test(NAME perf.memory_budget_record
                 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/memory_budget_check.py"
                         "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-548/memory.json" --record)
        set_tests_properties(perf.memory_budget_record PROPERTIES PASS_REGULAR_EXPRESSION "memory_budget_check: OK rows=16" TIMEOUT 120)
        add_test(NAME perf.memory_budget_smoke
                 COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_studio_tests>" "-DPROGRAM=memory_budget_bench"
                         "-DOUT=${CMAKE_CURRENT_BINARY_DIR}/memory_budget_smoke_$<CONFIG>.json"
                         "-DPY=${Python3_EXECUTABLE}" "-DCHECK=${PROJECT_SOURCE_DIR}/scripts/memory_budget_check.py"
                         -P "${CMAKE_CURRENT_SOURCE_DIR}/perf/memory_budget_smoke.cmake")
        set_tests_properties(perf.memory_budget_smoke PROPERTIES PASS_REGULAR_EXPRESSION "memory_budget smoke: OK" TIMEOUT 900
            RUN_SERIAL TRUE
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endif()
endif()
# MG-551: performance gate. The benchmarks themselves run through scripts/run-performance-gate.ps1 (tens of minutes),
# never in CTest; CTest checks the gate rules on fixtures and the recorded gate run of the baseline host.
if(Python3_EXECUTABLE)
    add_test(NAME perf.performance_gate_checker
             COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/performance_gate.py" --selftest "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/perf")
    set_tests_properties(perf.performance_gate_checker PROPERTIES PASS_REGULAR_EXPRESSION "performance_gate: selftest OK cases=6" TIMEOUT 120)
    add_test(NAME perf.performance_gate_record
             COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/performance_gate.py" check
                     "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-551/run-20261201T175404Z/gate.json")
    set_tests_properties(perf.performance_gate_record PROPERTIES PASS_REGULAR_EXPRESSION "performance_gate: OK metrics=60 " TIMEOUT 120)
    # The clean rerun of the two reports that the full run measured under concurrent load (other reports not run).
    add_test(NAME perf.performance_gate_rerun_record
             COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/performance_gate.py" check
                     "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-551/run-20261201T183644Z/gate.json")
    set_tests_properties(perf.performance_gate_rerun_record PROPERTIES PASS_REGULAR_EXPRESSION "performance_gate: OK metrics=60 " TIMEOUT 120)
endif()