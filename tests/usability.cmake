# Round 3 usability and fault-injection testing (MG-552..). Included from tests/CMakeLists.txt.
# The task success harness is scripted automation of the real studio; its numbers are not a usability result.

find_package(Python3 3.10 COMPONENTS Interpreter)

# MG-552: report checker self-test (valid fixture accepted; missing label, human-result claim, wrong statistics,
# unstable counts, gap without owner, timing without host load, personal path, wrong run outcome, missing journey and a
# Debug record rejected) and the recorded Release report of this host.
if(Python3_EXECUTABLE)
    add_test(NAME usability.task_success_checker
             COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/task_success_check.py"
                     --selftest "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/usability")
    set_tests_properties(usability.task_success_checker PROPERTIES PASS_REGULAR_EXPRESSION "task_success_check: selftest OK cases=14" TIMEOUT 120)
    add_test(NAME usability.task_success_record
             COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/task_success_check.py"
                     "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-552/task-success.json" --record
                     --require first_song,edit,arrangement,compare,restore,resume)
    set_tests_properties(usability.task_success_record PROPERTIES PASS_REGULAR_EXPRESSION "task_success_check: OK journeys=6 runs=3" TIMEOUT 120)
    # MG-553: new-user record (no credentials met on both paths; workspace before composing met on the workspace launch,
    # met on the default first launch through File > New song..., MG-448 follow-up).
    add_test(NAME usability.new_user_record
             COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/task_success_check.py"
                     "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-553/new-user.json" --record --require new_user,new_user_workspace
                     --require-acceptance "new_user:no_credentials=met;new_user:workspace_before_compose=met;new_user_workspace:no_credentials=met;new_user_workspace:workspace_before_compose=met")
    set_tests_properties(usability.new_user_record PROPERTIES PASS_REGULAR_EXPRESSION "task_success_check: OK journeys=2 runs=3" TIMEOUT 120)
    # MG-554: professional record (every edit one version on one chain; only the active track changed).
    add_test(NAME usability.professional_record
             COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/task_success_check.py"
                     "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-554/professional.json" --record --require professional
                     --require-acceptance "professional:shared_revision=met;professional:no_inactive_track_change=met")
    set_tests_properties(usability.professional_record PROPERTIES PASS_REGULAR_EXPRESSION "task_success_check: OK journeys=1 runs=3" TIMEOUT 120)
    # MG-555: guided record (main changes only with the person's approvals; four decisions saved across a reopen).
    add_test(NAME usability.guided_record
             COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/task_success_check.py"
                     "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-555/guided.json" --record --require guided
                     --require-acceptance "guided:main_only_when_authorized=met;guided:decisions_saved=met")
    set_tests_properties(usability.guided_record PROPERTIES PASS_REGULAR_EXPRESSION "task_success_check: OK journeys=1 runs=3" TIMEOUT 120)
    # MG-556: collaborative record (draft and its staged results persist across a reopen; main never changes).
    add_test(NAME usability.collaborative_record
             COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/task_success_check.py"
                     "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-556/collaborative.json" --record --require collaborative
                     --require-acceptance "collaborative:draft_persists=met;collaborative:main_protected=met")
    set_tests_properties(usability.collaborative_record PROPERTIES PASS_REGULAR_EXPRESSION "task_success_check: OK journeys=1 runs=3" TIMEOUT 120)
    # MG-557: autonomous record (requests stop at the person's limit and after cancelling; main changes only by the
    # person's promotion, never overwriting its previous head).
    add_test(NAME usability.autonomous_record
             COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/task_success_check.py"
                     "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-557/autonomous.json" --record --require autonomous
                     --require-acceptance "autonomous:no_main_overwrite=met;autonomous:no_unapproved_provider_calls=met")
    set_tests_properties(usability.autonomous_record PROPERTIES PASS_REGULAR_EXPRESSION "task_success_check: OK journeys=1 runs=3" TIMEOUT 120)
    # MG-606: Round 4 journeys (start screen, MOCK Claude connect, MOCK loopback local detect, announced fallback, AI song,
    # MG-611 role tool loop, Studio/Panels tabs, Review page). Scripted automation with mocks only; not a usability result.
    add_test(NAME usability.round4_journeys_record
             COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/task_success_check.py"
                     "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-606/round4-journeys.json" --record
                     --require r4_start_offline,r4_claude_connect,r4_local_detect,r4_fallback,r4_ai_song,r4_tool_loop,r4_tabs,r4_review
                     --require-acceptance "r4_start_offline:nothing_contacted=met;r4_claude_connect:connected_with_consent=met;r4_local_detect:loopback_only=met;r4_fallback:fallback_announced_once=met;r4_ai_song:main_unchanged_until_approval=met;r4_tool_loop:tool_loop_offered=met")
    set_tests_properties(usability.round4_journeys_record PROPERTIES PASS_REGULAR_EXPRESSION "task_success_check: OK journeys=8 runs=3" TIMEOUT 120)
endif()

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
    set_property(TARGET task_success_harness PROPERTY MG_TEST_LINK_OPTIONS /MAP)
    if(Python3_EXECUTABLE)
        add_test(NAME usability.task_success_smoke
                 COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_studio_tests>" "-DPROGRAM=task_success_harness"
                         "-DOUT=${CMAKE_CURRENT_BINARY_DIR}/task_success_smoke_$<CONFIG>.json"
                         "-DPLAN=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/mgl/workbench/plan.mgl"
                         "-DREQUIRE=first_song,edit,arrangement,compare,restore,resume,new_user,new_user_workspace,professional,guided,collaborative,autonomous,r4_start_offline,r4_claude_connect,r4_local_detect,r4_fallback,r4_ai_song,r4_tool_loop,r4_tabs,r4_review"
                         "-DPY=${Python3_EXECUTABLE}" "-DCHECK=${PROJECT_SOURCE_DIR}/scripts/task_success_check.py"
                         -P "${CMAKE_CURRENT_SOURCE_DIR}/usability/task_success_smoke.cmake")
        set_tests_properties(usability.task_success_smoke PROPERTIES PASS_REGULAR_EXPRESSION "task_success smoke: OK" TIMEOUT 900
            RUN_SERIAL TRUE
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endif()
endif()
