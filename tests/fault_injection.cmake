# Studio 2.0 usability and fault-injection testing (MG-558..MG-562): real helper processes killed with TerminateProcess at
# exact acknowledged points on real SQLite song folders, reopened through the studio's startup. Process-kill evidence
# only: no hardware power cut is performed or claimed (MG-351 owner step). Every provider is a scripted, labelled mock
# behind the provider factory's adapter seam; nothing is sent to any real endpoint. Included from tests/CMakeLists.txt.
if(COMMAND mg_add_qtest AND TARGET mg_gui AND TARGET mg_workspace_qt)
    set(_mg_fault_dir "${CMAKE_CURRENT_SOURCE_DIR}/fault")

    # Helper processes.
    mg_test_program(mg_qt_tests fault_dispatch_child fault/fault_dispatch_child.cpp)
    target_link_libraries(fault_dispatch_child PRIVATE mg_qtsupport mg_workspace_qt mg_core Qt6::Core)
    target_include_directories(fault_dispatch_child PRIVATE "${_mg_fault_dir}" "${CMAKE_CURRENT_SOURCE_DIR}/support")
    mg_apply_flags(fault_dispatch_child)
    mg_test_program(mg_qt_tests fault_candidate_child fault/fault_candidate_child.cpp)
    target_link_libraries(fault_candidate_child PRIVATE mg_workspace_qt mg_core Qt6::Core)
    target_include_directories(fault_candidate_child PRIVATE "${_mg_fault_dir}" "${CMAKE_CURRENT_SOURCE_DIR}/support")
    mg_apply_flags(fault_candidate_child)
    mg_test_program(mg_qt_tests fault_approval_child fault/fault_approval_child.cpp)
    target_link_libraries(fault_approval_child PRIVATE mg_workspace_qt mg_core Qt6::Core)
    target_include_directories(fault_approval_child PRIVATE "${_mg_fault_dir}" "${CMAKE_CURRENT_SOURCE_DIR}/support")
    mg_apply_flags(fault_approval_child)
    mg_test_program(mg_studio_tests fault_edit_child fault/fault_edit_child.cpp)
    target_link_libraries(fault_edit_child PRIVATE mg_gui mg_workspace_qt mg_qtsupport mg_core Qt6::Widgets)
    target_include_directories(fault_edit_child PRIVATE "${_mg_fault_dir}" "${CMAKE_CURRENT_SOURCE_DIR}/support")
    mg_apply_flags(fault_edit_child)

    # MG-558: crash before dispatch (intent committed, dispatch mark committed, inside the chain before the transport).
    mg_add_qtest(mg_studio_tests test_crash_before_dispatch fault/test_crash_before_dispatch.cpp)
    target_link_libraries(test_crash_before_dispatch PRIVATE mg_gui mg_qtsupport mg_workspace_qt Qt6::Widgets)
    target_include_directories(test_crash_before_dispatch PRIVATE "${_mg_fault_dir}" "${CMAKE_CURRENT_SOURCE_DIR}/support")
    target_compile_definitions(test_crash_before_dispatch PRIVATE MG_FAULT_DISPATCH_CHILD="$<TARGET_FILE:mg_qt_tests>" MG_FAULT_DISPATCH_CHILD_PROGRAM="fault_dispatch_child")
    # MG-4181: not RUN_SERIAL; own temporary folder, own helper processes (killed by handle, never by name), no time judged.
    # The same holds for the crash tests below; each writes its own record for the fault tally.
    set_tests_properties(test_crash_before_dispatch PROPERTIES TIMEOUT 600)

    # MG-559: crash after dispatch (during the provider call, after the answer, inside the receipt transaction).
    mg_add_qtest(mg_studio_tests test_crash_after_dispatch fault/test_crash_after_dispatch.cpp)
    target_link_libraries(test_crash_after_dispatch PRIVATE mg_gui mg_qtsupport mg_workspace_qt Qt6::Widgets)
    target_include_directories(test_crash_after_dispatch PRIVATE "${_mg_fault_dir}" "${CMAKE_CURRENT_SOURCE_DIR}/support")
    target_compile_definitions(test_crash_after_dispatch PRIVATE MG_FAULT_DISPATCH_CHILD="$<TARGET_FILE:mg_qt_tests>" MG_FAULT_DISPATCH_CHILD_PROGRAM="fault_dispatch_child")
    set_tests_properties(test_crash_after_dispatch PROPERTIES TIMEOUT 600)

    # MG-560: crash after candidate commit (provider receipt and MG-363 role candidate, killed after the durable write).
    mg_add_qtest(mg_studio_tests test_crash_after_candidate fault/test_crash_after_candidate.cpp)
    target_link_libraries(test_crash_after_candidate PRIVATE mg_gui mg_qtsupport mg_workspace_qt Qt6::Widgets)
    target_include_directories(test_crash_after_candidate PRIVATE "${_mg_fault_dir}" "${CMAKE_CURRENT_SOURCE_DIR}/support")
    target_compile_definitions(test_crash_after_candidate PRIVATE MG_FAULT_DISPATCH_CHILD="$<TARGET_FILE:mg_qt_tests>" MG_FAULT_DISPATCH_CHILD_PROGRAM="fault_dispatch_child"
                                                                  MG_FAULT_CANDIDATE_CHILD="$<TARGET_FILE:mg_qt_tests>" MG_FAULT_CANDIDATE_CHILD_PROGRAM="fault_candidate_child")
    set_tests_properties(test_crash_after_candidate PROPERTIES TIMEOUT 900)

    # MG-561: crash during approval (every statement of every write transaction of the MG-454 approval, both phases).
    mg_add_qtest(mg_studio_tests test_crash_during_approval fault/test_crash_during_approval.cpp)
    target_link_libraries(test_crash_during_approval PRIVATE mg_gui mg_qtsupport mg_workspace_qt Qt6::Widgets)
    target_include_directories(test_crash_during_approval PRIVATE "${_mg_fault_dir}" "${CMAKE_CURRENT_SOURCE_DIR}/support")
    target_compile_definitions(test_crash_during_approval PRIVATE MG_FAULT_APPROVAL_CHILD="$<TARGET_FILE:mg_qt_tests>" MG_FAULT_APPROVAL_CHILD_PROGRAM="fault_approval_child")
    set_tests_properties(test_crash_during_approval PROPERTIES TIMEOUT 1800)

    # MG-562: crash during manual edit (drag preview, debounce window, every statement of the save, acknowledged save).
    mg_add_qtest(mg_studio_tests test_crash_during_manual_edit fault/test_crash_during_manual_edit.cpp)
    target_link_libraries(test_crash_during_manual_edit PRIVATE mg_gui mg_qtsupport mg_workspace_qt Qt6::Widgets)
    target_include_directories(test_crash_during_manual_edit PRIVATE "${_mg_fault_dir}" "${CMAKE_CURRENT_SOURCE_DIR}/support")
    target_compile_definitions(test_crash_during_manual_edit PRIVATE MG_FAULT_EDIT_CHILD="$<TARGET_FILE:mg_studio_tests>" MG_FAULT_EDIT_CHILD_PROGRAM="fault_edit_child")
    set_tests_properties(test_crash_during_manual_edit PROPERTIES TIMEOUT 900)
    # MG-1938: fault recovery tally (recovered over injected across the five fixtures above, with the denominator). The
    # fixtures write one record each into the build's fault-tally folder; a clean step empties it first, and CTest
    # fixtures order clean -> the five fault fixtures -> the tally (selecting the tally runs the fixtures).
    set(_mg_fault_tally_dir "${CMAKE_BINARY_DIR}/fault-tally")
    set(_mg_fault_fixtures test_crash_before_dispatch test_crash_after_dispatch test_crash_after_candidate
                           test_crash_during_approval test_crash_during_manual_edit)
    foreach(_t IN LISTS _mg_fault_fixtures)
        target_compile_definitions(${_t} PRIVATE MG_FAULT_TALLY_DIR="${_mg_fault_tally_dir}")
        set_tests_properties(${_t} PROPERTIES FIXTURES_SETUP mg_fault_tally FIXTURES_REQUIRED mg_fault_tally_clean)
    endforeach()
    add_test(NAME core.fault_tally_clean COMMAND ${CMAKE_COMMAND} -E rm -rf "${_mg_fault_tally_dir}")
    set_tests_properties(core.fault_tally_clean PROPERTIES FIXTURES_SETUP mg_fault_tally_clean)
    add_test(NAME backlog.cap_0392.ac01_fault_recovery_tally
             COMMAND ${CMAKE_COMMAND} -DTALLY_DIR=${_mg_fault_tally_dir} -P "${_mg_fault_dir}/fault_tally.cmake")
    set_tests_properties(backlog.cap_0392.ac01_fault_recovery_tally PROPERTIES FIXTURES_REQUIRED mg_fault_tally
                         PASS_REGULAR_EXPRESSION "fault_tally: OK" TIMEOUT 120)
endif()
