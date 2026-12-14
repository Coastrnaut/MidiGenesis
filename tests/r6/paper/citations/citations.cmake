# MG-663 citation integrity check in the release: offline, read-only recount of the paper's counted links,
# sha256 of cached copies and manuscript identifier resolution (scripts/experiments/citations.py). Stdlib Python
# run with `python -I`; sockets are made to fail inside the tests and the paper directory is hashed before and after.
# Included from tests/governance/CMakeLists.txt inside the Python3 guard (Release suite only, governance. prefix).
set(_mg663_test "${PROJECT_SOURCE_DIR}/tests/r6/paper/citations/test_citations.py")
add_test(NAME governance.r6_citations_recount COMMAND ${Python3_EXECUTABLE} -I "${_mg663_test}" recount)
add_test(NAME governance.r6_citations_cache_hashes COMMAND ${Python3_EXECUTABLE} -I "${_mg663_test}" cache)
add_test(NAME governance.r6_citations_keys COMMAND ${Python3_EXECUTABLE} -I "${_mg663_test}" keys)
set_tests_properties(governance.r6_citations_recount PROPERTIES LABELS governance TIMEOUT 180
    PASS_REGULAR_EXPRESSION "r6_citations_recount: OK")
set_tests_properties(governance.r6_citations_cache_hashes PROPERTIES LABELS governance TIMEOUT 180
    PASS_REGULAR_EXPRESSION "r6_citations_cache_hashes: OK")
set_tests_properties(governance.r6_citations_keys PROPERTIES LABELS governance TIMEOUT 180
    PASS_REGULAR_EXPRESSION "r6_citations_keys: OK")
# Chore C41: the record names its source_commit and `evidence.py release pins` (the certificate-B input-pin check)
# passes a fresh record and fails a stale one, on a planted git root only.
add_test(NAME governance.r6_citations_source_pins COMMAND ${Python3_EXECUTABLE} -I "${_mg663_test}" pins)
set_tests_properties(governance.r6_citations_source_pins PROPERTIES LABELS governance TIMEOUT 300
    PASS_REGULAR_EXPRESSION "r6_citations_source_pins: OK")
# MG-1116 (the refactor plan F43-D2): the C++ counting rule (MG-1017) equals the Python rule on the planted paper folder.
if(TARGET mg_evidence)
    add_test(NAME governance.r8_citations_rule_parity
             COMMAND ${CMAKE_COMMAND} "-DEVIDENCE=$<TARGET_FILE:mg_evidence>" "-DPYTHON=${Python3_EXECUTABLE}"
                     "-DREPO=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_BINARY_DIR}/test-temp/governance.r8_citations_rule_parity"
                     -P "${CMAKE_CURRENT_LIST_DIR}/rule_parity.cmake")
    set_tests_properties(governance.r8_citations_rule_parity PROPERTIES LABELS governance TIMEOUT 600
                         PASS_REGULAR_EXPRESSION "r8_citations_rule_parity: OK")
endif()
