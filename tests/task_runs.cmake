# Task runs of the studio and the command line: repairs, stage progress, resume routing, the coordinator's limits.

# MG-2188: after a local repair the global checks run again on the whole song (read from the run log of `studio auto`).
if(TARGET midigenesis_ws)
    add_test(NAME backlog.cap_0550.ac01_re_check_whole_song_after_local_repa
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DROOT=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/whole_song_recheck"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/orchestration/recheck/whole_song_recheck.cmake")
    set_tests_properties(backlog.cap_0550.ac01_re_check_whole_song_after_local_repa PROPERTIES
        PASS_REGULAR_EXPRESSION "whole_song_recheck: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-3019: every stage of a compose reports its progress and time; parts the time limit left are marked as deferred.
# (The ledger's two criteria, CX016-0216 and CX016-0316, have the same words; this test holds for both.)
mg_test_program(mg_core_tests stage_progress_check core_standalone/stage_progress_check.cpp)
target_link_libraries(stage_progress_check PRIVATE mg_core)
mg_apply_flags(stage_progress_check)
add_test(NAME backlog.cx016_0216.ac01_stage_progress_and_time COMMAND mg_core_tests stage_progress_check)
set_tests_properties(backlog.cx016_0216.ac01_stage_progress_and_time PROPERTIES PASS_REGULAR_EXPRESSION "stage_progress_check: OK" TIMEOUT 600)
if(TARGET midigenesis_ws)
    add_test(NAME cli.compose_progress
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DROOT=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/compose_progress" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/compose_progress.cmake")
    set_tests_properties(cli.compose_progress PROPERTIES PASS_REGULAR_EXPRESSION "compose_progress: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
