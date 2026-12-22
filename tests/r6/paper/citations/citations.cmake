# MG-1116 (F43-D2): the citations recount reads the paper by pinned commit and sha256, and the C++ counting rule equals
# the Python rule on the planted paper folder. Included from tests/governance/CMakeLists.txt inside the Python3 guard.
# Phase 2 D3 (cf1b87619f) retired this file while the feature was pending; the two checks are registered again here.
if(TARGET mg_evidence)
    add_test(NAME governance.r6_citations_recount
             COMMAND ${CMAKE_COMMAND} "-DEVIDENCE=$<TARGET_FILE:mg_evidence>" "-DREPO=${PROJECT_SOURCE_DIR}"
                     "-DWORK=${CMAKE_BINARY_DIR}/test-temp/governance.r6_citations_recount"
                     -P "${CMAKE_CURRENT_LIST_DIR}/recount_pinned.cmake")
    set_tests_properties(governance.r6_citations_recount PROPERTIES LABELS governance TIMEOUT 600
                         PASS_REGULAR_EXPRESSION "r6_citations_recount: OK")
    add_test(NAME governance.r8_citations_rule_parity
             COMMAND ${CMAKE_COMMAND} "-DEVIDENCE=$<TARGET_FILE:mg_evidence>" "-DPYTHON=${Python3_EXECUTABLE}"
                     "-DREPO=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_BINARY_DIR}/test-temp/governance.r8_citations_rule_parity"
                     -P "${CMAKE_CURRENT_LIST_DIR}/rule_parity.cmake")
    set_tests_properties(governance.r8_citations_rule_parity PROPERTIES LABELS governance TIMEOUT 600
                         PASS_REGULAR_EXPRESSION "r8_citations_rule_parity: OK")
endif()
