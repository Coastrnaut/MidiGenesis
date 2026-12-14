# Studio 2.0 usability and fault-injection testing (MG-552..). Included from tests/CMakeLists.txt.
# The task success harness is scripted automation of the real studio; its numbers are not a usability result.

# MG-552..MG-557, MG-606: the report checker self-test and the recorded reports (usability.task_success_checker,
# usability.*_record) are mg_repo_check task-success tests in tests/repo_check/batches/r6-270.cmake (MG-846).

# MG-552: the harness itself (links the studio GUI library) and a counts-only smoke of every journey (one run).
if(MIDIGENESIS_BUILD_QT AND TARGET mg_gui)
    mg_test_program(mg_studio_tests task_success_harness tools/task_harness/main.cpp tools/task_harness/harness.cpp tools/task_harness/journeys_base.cpp
                                        tools/task_harness/journeys_new_user.cpp
                                        tools/task_harness/journeys_professional.cpp
                                        tools/task_harness/journeys_guided.cpp
                                        tools/task_harness/journeys_collaborative.cpp
                                        tools/task_harness/journeys_autonomous.cpp
                                        tools/task_harness/journeys_round4.cpp)
    target_link_libraries(task_success_harness PRIVATE mg_gui Qt6::Widgets Qt6::Network Qt6::Test)
    target_compile_definitions(task_success_harness PRIVATE MG_BUILD_CONFIG=$<CONFIG>)
    mg_apply_flags(task_success_harness)
    # /MAP on the runner that holds the harness resolves the crash report offsets printed by main.cpp.
    if(MSVC)
        set_property(TARGET task_success_harness PROPERTY MG_TEST_LINK_OPTIONS /MAP)
    endif()
    # The checker step runs `mg_repo_check task-success` (MG-846; was scripts/task_success_check.py).
    add_test(NAME usability.task_success_smoke
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_studio_tests>" "-DPROGRAM=task_success_harness"
                     "-DOUT=${CMAKE_CURRENT_BINARY_DIR}/task_success_smoke_$<CONFIG>.json"
                     "-DPLAN=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/mgl/workbench/plan.mgl"
                     "-DREQUIRE=first_song,edit,arrangement,compare,restore,resume,new_user,new_user_workspace,professional,guided,collaborative,autonomous,r4_start_offline,r4_claude_connect,r4_local_detect,r4_fallback,r4_ai_song,r4_tool_loop,r4_tabs,r4_review"
                     "-DCHECKER=$<TARGET_FILE:mg_repo_check>" "-DROOT=${PROJECT_SOURCE_DIR}"
                     -P "${CMAKE_CURRENT_SOURCE_DIR}/usability/task_success_smoke.cmake")
    set_tests_properties(usability.task_success_smoke PROPERTIES PASS_REGULAR_EXPRESSION "task_success smoke: OK" TIMEOUT 900
        # Kept RUN_SERIAL (MG-1197 proof, 2026-12-10): beside the parallel suite at -j 24 the r4_local_detect journey
        # timed out once (10000 ms bound waiting for the local model offer); a timing bound, so it runs alone.
        RUN_SERIAL TRUE
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
