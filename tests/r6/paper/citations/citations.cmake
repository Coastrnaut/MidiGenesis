# MG-663 (R6-086) citation integrity check in the release: offline, read-only recount of the paper's counted links,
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
