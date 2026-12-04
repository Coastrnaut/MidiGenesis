# MG-650 (R6-247) claims-code alignment checks: README status vs ledger, README loopback wording vs the
# local-detection trigger policy, engines guide determinism scope, MG-215 soft-range amendment. Offline, read-only,
# stdlib Python (`python -I`); each test runs its check and a planted negative self-test. Included from
# tests/CMakeLists.txt inside the Python3 guard; the governance./docs. prefixes keep them in the Release suite only.
set(_mg650_check "${PROJECT_SOURCE_DIR}/tests/r6/claims_docs/check_claims_docs.py")
add_test(NAME governance.r6_readme_status COMMAND ${Python3_EXECUTABLE} -I "${_mg650_check}" readme-status)
set_tests_properties(governance.r6_readme_status PROPERTIES TIMEOUT 60
    PASS_REGULAR_EXPRESSION "r6_readme_status: OK round [0-9]+ records [0-9]+; self-test ([0-9]+)/[0-9]+ planted rejected")
add_test(NAME docs.r6_readme_loopback_wording COMMAND ${Python3_EXECUTABLE} -I "${_mg650_check}" loopback)
set_tests_properties(docs.r6_readme_loopback_wording PROPERTIES TIMEOUT 60
    PASS_REGULAR_EXPRESSION "r6_readme_loopback_wording: OK [0-9]+ triggers; self-test [0-9]+/[0-9]+ planted rejected")
add_test(NAME docs.r6_engines_determinism_scope COMMAND ${Python3_EXECUTABLE} -I "${_mg650_check}" engines)
set_tests_properties(docs.r6_engines_determinism_scope PROPERTIES TIMEOUT 60
    PASS_REGULAR_EXPRESSION "r6_engines_determinism_scope: OK [0-9]+ libm files; self-test [0-9]+/[0-9]+ planted rejected")
add_test(NAME docs.r6_spec215_soft_tempo COMMAND ${Python3_EXECUTABLE} -I "${_mg650_check}" spec215)
set_tests_properties(docs.r6_spec215_soft_tempo PROPERTIES TIMEOUT 60
    PASS_REGULAR_EXPRESSION "r6_spec215_soft_tempo: OK commit a7b6f391 full [0-9.]+ warn [0-9.]+; self-test [0-9]+/[0-9]+ planted rejected")
