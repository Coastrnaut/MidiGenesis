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
endif()

# MG-542: studio journeys baseline tool (paint, edit, save, open, generate, playback); smoke pass with 1 warm-up and
# 3 repetitions on the offscreen platform, then the checker on its report.
if(MIDIGENESIS_BUILD_QT AND TARGET mg_gui)
    add_executable(studio_baseline tools/studio_baseline.cpp)
    target_link_libraries(studio_baseline PRIVATE mg_gui Qt6::Widgets psapi)
    target_compile_definitions(studio_baseline PRIVATE MG_BUILD_CONFIG=$<CONFIG>)
    mg_apply_flags(studio_baseline)
    if(Python3_EXECUTABLE)
        add_test(NAME perf.studio_baseline_smoke
                 COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:studio_baseline>"
                         "-DOUT=${CMAKE_CURRENT_BINARY_DIR}/studio_baseline_smoke_$<CONFIG>.json"
                         "-DPY=${Python3_EXECUTABLE}" "-DCHECK=${PROJECT_SOURCE_DIR}/scripts/perf_baseline_check.py"
                         -P "${CMAKE_CURRENT_SOURCE_DIR}/perf/studio_baseline_smoke.cmake")
        set_tests_properties(perf.studio_baseline_smoke PROPERTIES PASS_REGULAR_EXPRESSION "studio_baseline smoke: OK" TIMEOUT 900
            RUN_SERIAL TRUE
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endif()
endif()
