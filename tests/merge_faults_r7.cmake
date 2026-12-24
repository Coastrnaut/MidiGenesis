# Merge faults of the 2026-12-22 re-check (MG-4155, MG-4156, MG-4120, MG-4109). Qt-free checks in every preset; planted versions only.

# MG-4155: a draft that locks a track, note, chord or section can be merged; the lock is named as left out (lock_not_merged).
mg_test_program(mg_core_tests mg4155_draft_lock_merge_check core_standalone/mg4155_draft_lock_merge_check.cpp)
target_link_libraries(mg4155_draft_lock_merge_check PRIVATE mg_core)
mg_apply_flags(mg4155_draft_lock_merge_check)
add_test(NAME ws.mg4155_draft_lock_merge COMMAND mg_core_tests mg4155_draft_lock_merge_check)
set_tests_properties(ws.mg4155_draft_lock_merge PROPERTIES PASS_REGULAR_EXPRESSION "mg4155_draft_lock_merge_check: OK" TIMEOUT 300)
if(TARGET mg_mcp)
    mg_test_program(mg_core_tests mg4155_draft_lock_mcp_check core_standalone/mg4155_draft_lock_mcp_check.cpp)
    target_link_libraries(mg4155_draft_lock_mcp_check PRIVATE mg_mcp)
    mg_apply_flags(mg4155_draft_lock_mcp_check)
    add_test(NAME ws.mg4155_draft_lock_mcp COMMAND mg_core_tests mg4155_draft_lock_mcp_check)
    set_tests_properties(ws.mg4155_draft_lock_mcp PROPERTIES PASS_REGULAR_EXPRESSION "mg4155_draft_lock_mcp_check: OK" TIMEOUT 300)
endif()

# MG-4156: a proposal made on an older version is not stale because the tempo changed; a tempo both changed is a conflict.
mg_test_program(mg_core_tests mg4156_stale_tempo_check core_standalone/mg4156_stale_tempo_check.cpp)
target_link_libraries(mg4156_stale_tempo_check PRIVATE mg_core)
mg_apply_flags(mg4156_stale_tempo_check)
add_test(NAME ws.mg4156_stale_tempo COMMAND mg_core_tests mg4156_stale_tempo_check)
set_tests_properties(ws.mg4156_stale_tempo PROPERTIES PASS_REGULAR_EXPRESSION "mg4156_stale_tempo_check: OK" TIMEOUT 300)

# MG-4120: accepting or merging keeps the title (and an empty song takes the draft's metre).
mg_test_program(mg_core_tests mg4120_title_merge_check core_standalone/mg4120_title_merge_check.cpp)
target_link_libraries(mg4120_title_merge_check PRIVATE mg_core)
mg_apply_flags(mg4120_title_merge_check)
add_test(NAME ws.mg4120_title_merge COMMAND mg_core_tests mg4120_title_merge_check)
set_tests_properties(ws.mg4120_title_merge PROPERTIES PASS_REGULAR_EXPRESSION "mg4120_title_merge_check: OK" TIMEOUT 300)
if(TARGET midigenesis_ws)
    add_test(NAME cli.ws.mg4120_title_chain COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>"
             "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg4120_title_chain" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/ws_mg4120_title_chain.cmake")
    set_tests_properties(cli.ws.mg4120_title_chain PROPERTIES PASS_REGULAR_EXPRESSION "mg4120_title_chain: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-4109: a new draft branch and its first version are stored together; a refused or failed suggestion leaves nothing.
mg_test_program(mg_core_tests mg4109_draft_together_check core_standalone/mg4109_draft_together_check.cpp)
target_link_libraries(mg4109_draft_together_check PRIVATE mg_core)
mg_apply_flags(mg4109_draft_together_check)
add_test(NAME ws.mg4109_draft_together COMMAND mg_core_tests mg4109_draft_together_check)
set_tests_properties(ws.mg4109_draft_together PROPERTIES PASS_REGULAR_EXPRESSION "mg4109_draft_together_check: OK" TIMEOUT 300)
if(TARGET mg_mcp)
    mg_test_program(mg_core_tests mg4109_draft_together_mcp_check core_standalone/mg4109_draft_together_mcp_check.cpp)
    target_link_libraries(mg4109_draft_together_mcp_check PRIVATE mg_mcp)
    mg_apply_flags(mg4109_draft_together_mcp_check)
    add_test(NAME ws.mg4109_draft_together_mcp COMMAND mg_core_tests mg4109_draft_together_mcp_check)
    set_tests_properties(ws.mg4109_draft_together_mcp PROPERTIES PASS_REGULAR_EXPRESSION "mg4109_draft_together_mcp_check: OK" TIMEOUT 300)
endif()
if(MIDIGENESIS_BUILD_QT)
    mg_test_program(mg_qt_tests mg4109_draft_second_reader_check qt/mg4109_draft_second_reader_check.cpp)
    target_link_libraries(mg4109_draft_second_reader_check PRIVATE mg_core mg_workspace_qt Qt6::Core Qt6::Sql)
    mg_apply_flags(mg4109_draft_second_reader_check)
    add_test(NAME ws.mg4109_draft_second_reader COMMAND mg_qt_tests mg4109_draft_second_reader_check
             "${CMAKE_CURRENT_BINARY_DIR}/mg4109_second_reader")
    set_tests_properties(ws.mg4109_draft_second_reader PROPERTIES PASS_REGULAR_EXPRESSION "mg4109_draft_second_reader_check: OK"
        TIMEOUT 300 ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-4256: a new draft and everything it holds are stored in one step; a list names every place that creates a branch by itself.
mg_test_program(mg_core_tests mg4256_draft_in_one_step_check core_standalone/mg4256_draft_in_one_step_check.cpp)
target_link_libraries(mg4256_draft_in_one_step_check PRIVATE mg_core)
mg_apply_flags(mg4256_draft_in_one_step_check)
add_test(NAME backlog.mg_4256.draft_in_one_step COMMAND mg_core_tests mg4256_draft_in_one_step_check)
set_tests_properties(backlog.mg_4256.draft_in_one_step PROPERTIES PASS_REGULAR_EXPRESSION "mg4256_draft_in_one_step_check: OK" TIMEOUT 120)
add_test(NAME backlog.mg_4256.branch_places COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}"
         -P "${PROJECT_SOURCE_DIR}/tests/core_standalone/mg4256/branch_places.cmake")
set_tests_properties(backlog.mg_4256.branch_places PROPERTIES PASS_REGULAR_EXPRESSION "branch_places: OK" TIMEOUT 60)
add_test(NAME backlog.mg_4256.branch_places_planted COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}" -DPLANT=place
         -P "${PROJECT_SOURCE_DIR}/tests/core_standalone/mg4256/branch_places.cmake")
set_tests_properties(backlog.mg_4256.branch_places_planted PROPERTIES PASS_REGULAR_EXPRESSION "FAIL src/planted/new_place.cpp.*branch_places: 1 failure" TIMEOUT 60)
add_test(NAME backlog.mg_4256.branch_places_order_planted COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}" -DPLANT=order
         -P "${PROJECT_SOURCE_DIR}/tests/core_standalone/mg4256/branch_places.cmake")
set_tests_properties(backlog.mg_4256.branch_places_order_planted PROPERTIES
    PASS_REGULAR_EXPRESSION "FAIL src/cli/studio/studio_song.cpp: the draft must be created.*branch_places: 1 failure" TIMEOUT 60)

# MG-4310, MG-5030: a metre in words is read by one rule on every route, or named; both Writes refuse an open metre.
mg_test_program(mg_core_tests mg4310_metre_words_check core_standalone/mg4310_metre_words_check.cpp)
target_link_libraries(mg4310_metre_words_check PRIVATE mg_core)
mg_apply_flags(mg4310_metre_words_check)
foreach(_case read named write stored planted)
    add_test(NAME core.metre_words_${_case} COMMAND mg_core_tests mg4310_metre_words_check ${_case})
    set_tests_properties(core.metre_words_${_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg4310_metre_words_check: OK" TIMEOUT 120)
endforeach()
if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws)
    foreach(_plant OFF ON)
        set(_name "cli.metre_words")
        set(_pass "metre_words: OK")
        if(_plant)
            set(_name "cli.metre_words_planted")
            set(_pass "metre_words: [0-9]+ failure")
        endif()
        add_test(NAME ${_name}
            COMMAND ${CMAKE_COMMAND} "-DMG=$<TARGET_FILE:midigenesis>" "-DWS=$<TARGET_FILE:midigenesis_ws>"
                    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/metre_words_${_plant}" -DPLANT=${_plant}
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/metre_words.cmake")
        set_tests_properties(${_name} PROPERTIES TIMEOUT 900 PASS_REGULAR_EXPRESSION "${_pass}"
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    endforeach()
endif()

# MG-4378: a proposal of the person's AI step has a place in a song whose notes an AI wrote; everything else is refused.
mg_test_program(mg_core_tests mg4378_proposal_in_ai_song_check core_standalone/mg4378_proposal_in_ai_song_check.cpp)
target_link_libraries(mg4378_proposal_in_ai_song_check PRIVATE mg_core)
mg_apply_flags(mg4378_proposal_in_ai_song_check)
add_test(NAME ws.mg4378_proposal_in_ai_song COMMAND mg_core_tests mg4378_proposal_in_ai_song_check)
add_test(NAME backlog.mg_4378.ac02 COMMAND mg_core_tests mg4378_proposal_in_ai_song_check)
set_tests_properties(ws.mg4378_proposal_in_ai_song backlog.mg_4378.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "mg4378_proposal_in_ai_song_check: OK" TIMEOUT 300)
