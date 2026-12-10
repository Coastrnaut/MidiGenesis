# Round 8 MG-1015 (F31-A): the 42-entry crosswalk (entries.tsv), its check and retirement query (crosswalk.cmake,
# R8F31-AC01), the planted self-test, and the call-provenance case (R8F31-AC03). Qt-free and offline; never reads
# out/ or the holdout. Included from tests/evidence/entries/CMakeLists.txt.
add_test(NAME evidence.r8_crosswalk
         COMMAND ${CMAKE_COMMAND} "-DREPO=${PROJECT_SOURCE_DIR}" -P "${CMAKE_CURRENT_LIST_DIR}/crosswalk.cmake")
set_tests_properties(evidence.r8_crosswalk PROPERTIES LABELS evidence TIMEOUT 120
                     PASS_REGULAR_EXPRESSION "r8_crosswalk: OK 42 rows" FAIL_REGULAR_EXPRESSION "crosswalk: FAIL")

add_test(NAME evidence.r8_crosswalk_selftest
         COMMAND ${CMAKE_COMMAND} "-DREPO=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r8-crosswalk-selftest"
                 -P "${CMAKE_CURRENT_LIST_DIR}/crosswalk_selftest.cmake")
set_tests_properties(evidence.r8_crosswalk_selftest PROPERTIES LABELS evidence TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "r8_crosswalk_selftest: OK" FAIL_REGULAR_EXPRESSION "FAIL: case")

if(TARGET mg_evidence_lib)
    add_executable(mg_evidence_r8_call_provenance_tests "${CMAKE_CURRENT_LIST_DIR}/test_call_provenance.cpp")
    target_link_libraries(mg_evidence_r8_call_provenance_tests PRIVATE mg_evidence_lib)
    mg_apply_flags(mg_evidence_r8_call_provenance_tests)
    add_test(NAME evidence.r8_call_provenance COMMAND mg_evidence_r8_call_provenance_tests)
    set_tests_properties(evidence.r8_call_provenance PROPERTIES LABELS evidence TIMEOUT 120
                         PASS_REGULAR_EXPRESSION "r8_call_provenance: OK" FAIL_REGULAR_EXPRESSION "FAIL:")
endif()
