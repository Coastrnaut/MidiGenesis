# Round 7 mg_evidence tests (MG-906 onward; tools/evidence). Included from tests/CMakeLists.txt. CTest names start
# with `evidence.` (label evidence) or `governance.` (label governance). Planted fixtures only; never the holdout.

# MG-906: skeleton (help, version, envelope, exit codes, canonical forms) and the Qt/network guard proof.
add_test(NAME evidence.r7_skeleton
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}/skeleton"
                 "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_skeleton" -P "${CMAKE_CURRENT_LIST_DIR}/skeleton/skeleton.cmake")
set_tests_properties(evidence.r7_skeleton PROPERTIES LABELS evidence TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "r7_skeleton: OK")
add_test(NAME governance.r7_evidence_no_qt
         COMMAND ${CMAKE_COMMAND} "-DREPO=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_evidence_no_qt"
                 -P "${CMAKE_CURRENT_LIST_DIR}/no_qt.cmake")
set_tests_properties(governance.r7_evidence_no_qt PROPERTIES LABELS governance TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "r7_evidence_no_qt: OK")

# MG-907: equiv compare/export/report on planted pairs, the condition 9 real-shaped E35 pair and a planted git
# repository; equiv run refusals (all before any process starts) and old-vs-new runs with a stand-in runner.
add_test(NAME evidence.r7_equiv_compare
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}/equiv"
                 "-DREPO=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_equiv_compare"
                 -P "${CMAKE_CURRENT_LIST_DIR}/equiv/compare.cmake")
set_tests_properties(evidence.r7_equiv_compare PROPERTIES LABELS evidence TIMEOUT 600
                     PASS_REGULAR_EXPRESSION "r7_equiv_compare: OK")
if(Python3_EXECUTABLE)
    add_test(NAME evidence.r7_equiv_refuses_registered
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DPYTHON=${Python3_EXECUTABLE}"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_equiv_refuses_registered"
                     -P "${CMAKE_CURRENT_LIST_DIR}/equiv/refuses.cmake")
    set_tests_properties(evidence.r7_equiv_refuses_registered PROPERTIES LABELS evidence TIMEOUT 600
                         PASS_REGULAR_EXPRESSION "r7_equiv_refuses_registered: OK")
endif()
