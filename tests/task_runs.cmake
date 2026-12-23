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

# MG-2538: an interrupted session names its drafts; a failed run is traced to step and role; the two retry rules.
mg_test_program(mg_core_tests run_trace_check core_standalone/run_trace_check.cpp)
target_link_libraries(run_trace_check PRIVATE mg_core)
mg_apply_flags(run_trace_check)
add_test(NAME backlog.r8_265.ac02_retry_rules COMMAND mg_core_tests run_trace_check retry "${PROJECT_SOURCE_DIR}/docs/guides/ai-composer.md")
set_tests_properties(backlog.r8_265.ac02_retry_rules PROPERTIES PASS_REGULAR_EXPRESSION "run_trace_check: retry OK")
# criteria 3, 4 and 5, and the trace and first-copy parts of criterion 1
add_test(NAME backlog.r8_265.ac03_run_trace COMMAND mg_core_tests run_trace_check trace "${CMAKE_CURRENT_BINARY_DIR}/run_trace")
set_tests_properties(backlog.r8_265.ac03_run_trace PROPERTIES PASS_REGULAR_EXPRESSION "run_trace_check: trace OK")
if(TARGET midigenesis_ws)
    add_test(NAME backlog.r8_265.ac01_interrupted_info
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DROOT=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/interrupted_info" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/interrupted_info.cmake")
    set_tests_properties(backlog.r8_265.ac01_interrupted_info PROPERTIES PASS_REGULAR_EXPRESSION "interrupted_info: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-2975: the coordinator keeps specialists in their windows, refuses unusable proposals, and holds its limits.
mg_test_program(mg_core_tests coordinator_limits_check core_standalone/coordinator_limits_check.cpp)
target_link_libraries(coordinator_limits_check PRIVATE mg_core)
mg_apply_flags(coordinator_limits_check)
foreach(entry ac01_proposal_windows:windows ac02_invalid_proposals:invalid ac03_limits_and_stop:limits)
    string(REPLACE ":" ";" entry "${entry}")
    list(GET entry 0 name)
    list(GET entry 1 mode)
    add_test(NAME backlog.mg_2975.${name} COMMAND mg_core_tests coordinator_limits_check ${mode})
    set_tests_properties(backlog.mg_2975.${name} PROPERTIES PASS_REGULAR_EXPRESSION "coordinator_limits_check: ${mode} OK" TIMEOUT 300)
endforeach()

# MG-4103: the coordinator hands each tools-off answer's proposals to the caller before the next request.
mg_test_program(mg_core_tests mg4103_answer_hook_check core_standalone/mg4103_answer_hook_check.cpp)
target_link_libraries(mg4103_answer_hook_check PRIVATE mg_core)
mg_apply_flags(mg4103_answer_hook_check)
add_test(NAME backlog.mg4103.ac03_hook_core COMMAND mg_core_tests mg4103_answer_hook_check)
set_tests_properties(backlog.mg4103.ac03_hook_core PROPERTIES PASS_REGULAR_EXPRESSION "mg4103_answer_hook_check: OK" TIMEOUT 300)

# MG-3110: a song from a brief names the words of the brief that had no effect.
mg_test_program(mg_core_tests unused_brief_words_check core_standalone/unused_brief_words_check.cpp)
target_link_libraries(unused_brief_words_check PRIVATE mg_core)
mg_apply_flags(unused_brief_words_check)
add_test(NAME backlog.mg_3110.ac01_unused_words COMMAND mg_core_tests unused_brief_words_check)
set_tests_properties(backlog.mg_3110.ac01_unused_words PROPERTIES PASS_REGULAR_EXPRESSION "unused_brief_words_check: OK" TIMEOUT 300)
if(TARGET midigenesis_ws)
    add_test(NAME cli.compose_unused_words
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/compose_unused_words"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/compose_unused_words.cmake")
    set_tests_properties(cli.compose_unused_words PROPERTIES PASS_REGULAR_EXPRESSION "compose_unused_words: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-4237: a flipped key estimate alone does not reject an edit (brief re-check rule scale_share_v2; estimate_v1 kept by name).
mg_test_program(mg_core_tests mg4237_key_flip_recheck_check orchestration/recheck/key_flip_recheck_check.cpp)
target_link_libraries(mg4237_key_flip_recheck_check PRIVATE mg_core)
mg_apply_flags(mg4237_key_flip_recheck_check)
add_test(NAME core.mg4237_key_flip_recheck COMMAND mg_core_tests mg4237_key_flip_recheck_check)
set_tests_properties(core.mg4237_key_flip_recheck PROPERTIES PASS_REGULAR_EXPRESSION "mg4237_key_flip_recheck_check: OK" TIMEOUT 300)
if(TARGET midigenesis_ws)  # MG-4237: the same rule through `studio auto run|revise|album` and `studio auto log`
    # Optional: a midigenesis_ws built before MG-4237; the test then also compares the old rule's answers with it.
    set(MG4237_OLD_WS "" CACHE FILEPATH "MG-4237: a studio binary built before MG-4237 (optional)")
    add_test(NAME cli.mg4237_key_flip_auto_run
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DROOT=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg4237_key_flip_auto_run" "-DOLD_WS=${MG4237_OLD_WS}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/orchestration/recheck/key_flip_auto_run.cmake")
    set_tests_properties(cli.mg4237_key_flip_auto_run PROPERTIES
        PASS_REGULAR_EXPRESSION "mg4237_key_flip_auto_run: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
