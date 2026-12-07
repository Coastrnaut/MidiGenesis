# Chore C11 (2026-12-06): temporary-folder hygiene. mg_repo_check temp-cleanup flags temporary folders made by tests,
# drivers and harnesses without a removal path (tools/repo_check/checks/temp_cleanup.cpp); the parity record
# tests/repo_check/parity/c11.json replaces no file. governance.temp_leak (tests/governance/temp_leak.cmake) runs a
# representative set of formerly leaking tests against a private temporary folder and fails if anything is left in it.
mg_add_repo_check(NAME governance.temp_cleanup CHECK temp-cleanup
    PASS_REGULAR_EXPRESSION "temp cleanup: OK")
mg_add_repo_check(NAME governance.temp_cleanup_selftest CHECK temp-cleanup ARGS --self-test
    PASS_REGULAR_EXPRESSION "temp-cleanup self-test: OK")
