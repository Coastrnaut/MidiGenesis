# MG-4303, MG-4338 to MG-4342: private marks are real. Every test here is named private.* and has the label "private".
# Contract of the tests and their planted faults: specs/4303-mg-4303-private-marks/contracts/route-tests.md.

function(mg_private_test name program case)
    add_test(NAME ${name} COMMAND mg_core_tests ${program} ${case})
    set_tests_properties(${name} PROPERTIES PASS_REGULAR_EXPRESSION "${program} ${case}: OK" LABELS "private" TIMEOUT 120)
endfunction()

mg_test_program(mg_core_tests private_marks_check core_standalone/private_marks_check.cpp)
target_link_libraries(private_marks_check PRIVATE mg_core)
mg_apply_flags(private_marks_check)
foreach(_case life damage old history actors rebuild follow copy)
    mg_private_test(private.marks.${_case} private_marks_check ${_case})
endforeach()

# MG-4303: a read that can't tell whether something private is in the song counts as closed.
mg_test_program(mg_core_tests private_events_check core_standalone/private_events_check.cpp)
target_link_libraries(private_events_check PRIVATE mg_core)
mg_apply_flags(private_events_check)
foreach(_case cut many unknown newer)
    mg_private_test(private.events.${_case} private_events_check ${_case})
endforeach()
add_test(NAME private.events.written COMMAND mg_core_tests private_events_check written "${PROJECT_SOURCE_DIR}")
set_tests_properties(private.events.written PROPERTIES PASS_REGULAR_EXPRESSION "private_events_check written: OK" LABELS "private" TIMEOUT 120)

# MG-4338: a marked song reaches no AI. One test for each route; stand-ins only.
mg_test_program(mg_core_tests private_gate_check core_standalone/private_gate_check.cpp)
target_link_libraries(private_gate_check PRIVATE mg_core)
mg_apply_flags(private_gate_check)
mg_private_test(private.gate.rule private_gate_check rule)

# MG-4303 FR-035: who may state that a request holds no song.
mg_test_program(mg_core_tests private_no_song_check core_standalone/private_no_song_check.cpp)
target_link_libraries(private_no_song_check PRIVATE mg_core)
mg_apply_flags(private_no_song_check)
add_test(NAME policy.private_no_song COMMAND mg_core_tests private_no_song_check callers "${PROJECT_SOURCE_DIR}")
set_tests_properties(policy.private_no_song PROPERTIES PASS_REGULAR_EXPRESSION "private_no_song_check callers: OK" LABELS "private" TIMEOUT 120)

mg_test_program(mg_core_tests private_roles_check core_standalone/private_roles_check.cpp)
target_link_libraries(private_roles_check PRIVATE mg_core)
mg_apply_flags(private_roles_check)
mg_private_test(private.route.r7_roles_text private_roles_check r7_roles_text)
mg_private_test(private.route.r7_role_tools private_roles_check r7_role_tools)

mg_test_program(mg_core_tests private_routes_cli_check cli/studio/private_routes_cli_check.cpp)
target_link_libraries(private_routes_cli_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(private_routes_cli_check)
foreach(_case r8_critique r9_plan_file form_review)
    add_test(NAME private.route.${_case} COMMAND mg_core_tests private_routes_cli_check ${_case} "${CMAKE_CURRENT_BINARY_DIR}/private_${_case}")
    set_tests_properties(private.route.${_case} PROPERTIES PASS_REGULAR_EXPRESSION "private_routes_cli_check ${_case}: OK" LABELS "private" TIMEOUT 120)
endforeach()

# MG-4340: edits, copies, answers and files.
foreach(_program private_marks_edits_check private_answer_check private_export_check)
    mg_test_program(mg_core_tests ${_program} core_standalone/${_program}.cpp)
    target_link_libraries(${_program} PRIVATE mg_core)
    mg_apply_flags(${_program})
endforeach()
mg_private_test(private.marks.edits private_marks_edits_check edits)
mg_private_test(private.answer private_answer_check answers)
function(mg_private_file_test name program case)
    add_test(NAME ${name} COMMAND mg_core_tests ${program} ${case} ${ARGN})
    set_tests_properties(${name} PROPERTIES PASS_REGULAR_EXPRESSION "${program} ${case}: OK" LABELS "private" TIMEOUT 120)
endfunction()
mg_private_file_test(private.marks.other_song private_marks_edits_check other "${CMAKE_CURRENT_BINARY_DIR}/private_other_song")
mg_private_file_test(private.export.text private_export_check text "${PROJECT_SOURCE_DIR}/examples/morning_canon.mgl"
    "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/chart/industrial-035.mgchart")
mg_private_file_test(private.export.album private_export_check album "${PROJECT_SOURCE_DIR}/examples/morning_canon.mgl")
mg_private_file_test(private.export.import private_export_check import "${CMAKE_CURRENT_BINARY_DIR}/private_import")
# The built midigenesis program too: its export of a marked song warns (src/cli/main.cpp main -> sayPrivateParts).
if(TARGET midigenesis)
    mg_private_file_test(private.export.cli private_routes_cli_check export "${CMAKE_CURRENT_BINARY_DIR}/private_export_cli" $<TARGET_FILE:midigenesis>)
else()
    mg_private_file_test(private.export.cli private_routes_cli_check export "${CMAKE_CURRENT_BINARY_DIR}/private_export_cli")
endif()

# MG-4341: the command line. The markers say who runs the command, whoever runs the tests.
mg_test_program(mg_core_tests private_marks_cli_check cli/studio/private_marks_cli_check.cpp)
target_link_libraries(private_marks_cli_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(private_marks_cli_check)
mg_private_test(private.cli.person private_marks_cli_check person)
mg_private_test(private.cli.assistant private_marks_cli_check assistant)
set_tests_properties(private.cli.person PROPERTIES ENVIRONMENT
    "MIDIGENESIS_AGENT_SESSION=0;CLAUDECODE=0;CODEX_SANDBOX=0;MIDIGENESIS_STUDIO_SETTINGS=${CMAKE_CURRENT_BINARY_DIR}/private_cli_person/settings.ini")
set_tests_properties(private.cli.assistant PROPERTIES ENVIRONMENT
    "MIDIGENESIS_AGENT_SESSION=1;MIDIGENESIS_STUDIO_SETTINGS=${CMAKE_CURRENT_BINARY_DIR}/private_cli_assistant/settings.ini")  # MG-5354: not the person's data folder

# MG-5354: the earlier sends that the notice before a mark lists, from every place that records one.
mg_test_program(mg_core_tests earlier_sends_check core_standalone/earlier_sends_check.cpp)
target_link_libraries(earlier_sends_check PRIVATE mg_core)
mg_apply_flags(earlier_sends_check)
foreach(_case places new_song two_songs other_answer not_sent cut_off gaps words)
    mg_private_test(backlog.mg_5354.${_case} earlier_sends_check ${_case})
endforeach()

# MG-4342: the public pages and the program's own texts.
mg_test_program(mg_core_tests private_docs_check core_standalone/private_docs_check.cpp)
target_link_libraries(private_docs_check PRIVATE mg_core)
mg_apply_flags(private_docs_check)
mg_private_file_test(private.docs private_docs_check pages "${PROJECT_SOURCE_DIR}")

# name: the test; runner and program: the Qt program; slot: its test function.
function(mg_private_qtest name runner program slot)
    add_test(NAME ${name} COMMAND ${runner} ${program} ${slot})
    set_tests_properties(${name} PROPERTIES LABELS "private" RESOURCE_LOCK qt-offscreen TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endfunction()
if(MIDIGENESIS_BUILD_QT)
    foreach(_slot saved closed_copy running retry other_song no_fallback)
        mg_private_qtest(private.gate.${_slot} mg_qt_tests test_private_gate ${_slot})
    endforeach()
    foreach(_slot r10_batch r11_check unknown)
        mg_private_qtest(private.route.${_slot} mg_qt_tests test_private_gate ${_slot})
    endforeach()
    foreach(_slot r1_ask r1_edit r2_cli r3_create r4_compose r5_generate r6_region r7_window new_song_window pasted_text)
        mg_private_qtest(private.route.${_slot} mg_studio_tests test_private_routes ${_slot})
    endforeach()
    mg_private_qtest(private.export.window mg_studio_tests test_private_routes files_window)
    mg_private_qtest(private.export.rescued mg_studio_tests test_private_routes rescued_window)
    mg_private_qtest(private.marks.older_copies mg_studio_tests test_private_routes older_copies_window)
    mg_private_qtest(private.speed mg_studio_tests test_private_routes speed)
    set_tests_properties(private.speed PROPERTIES RUN_SERIAL TRUE)
    mg_private_qtest(private.window.copied mg_studio_tests test_private_routes copied_window)
    mg_private_qtest(private.window.closed_copy mg_studio_tests test_private_routes closed_copy_window)
    mg_private_qtest(private.window.damaged_history mg_studio_tests test_private_routes damaged_history_window)
    mg_private_qtest(private.window.marks mg_studio_tests test_private_marks_panel marks)
    mg_private_qtest(private.window.sent_before mg_studio_tests test_private_marks_panel sent_before)
    mg_private_qtest(private.window.line mg_studio_tests test_private_line every_place)
endif()

# MG-4339: a connected assistant gets nothing of a marked song. The real servers over stdio.
if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws_mcp AND TARGET midigenesis_mcp)
    mg_test_program(mg_qt_tests private_marks_mcp mcp/private_marks_mcp_check.cpp)
    target_link_libraries(private_marks_mcp PRIVATE mg_core mg_workspace_qt Qt6::Test Qt6::Core)
    target_compile_definitions(private_marks_mcp PRIVATE MG_WS_MCP_EXE="$<TARGET_FILE:midigenesis_ws_mcp>"
        MG_MCP_EXE="$<TARGET_FILE:midigenesis_mcp>" MG_PRIVATE_PLAN="${PROJECT_SOURCE_DIR}/examples/morning_canon.mgl")
    set_target_properties(private_marks_mcp PROPERTIES AUTOMOC ON)
    mg_apply_flags(private_marks_mcp)
    add_dependencies(private_marks_mcp midigenesis_ws_mcp midigenesis_mcp)
    foreach(_slot r12_song r12_song_states r12_closed_copy r12_files)
        mg_private_qtest(private.route.${_slot} mg_qt_tests private_marks_mcp ${_slot})
    endforeach()
endif()

# MG-4303 FR-012: restored copies, on real files and through the built midigenesis_ws.
if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws)
    mg_test_program(mg_qt_tests test_private_copies workspace_qt/test_private_copies.cpp)
    target_link_libraries(test_private_copies PRIVATE mg_core mg_workspace_qt Qt6::Test Qt6::Core Qt6::Sql)
    target_compile_definitions(test_private_copies PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>")
    set_target_properties(test_private_copies PROPERTIES AUTOMOC ON)
    mg_apply_flags(test_private_copies)
    add_dependencies(test_private_copies midigenesis_ws)
    foreach(_slot damaged locked stopped not_found other_copy command history_opened history_original history_restored history_cut salvaged no_identity)
        mg_private_qtest(private.copies.${_slot} mg_qt_tests test_private_copies ${_slot})
    endforeach()
endif()
