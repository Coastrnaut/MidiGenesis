# Batch plan item 293 (MG-869): close of the tooling consolidation. mg_repo_check no-python-tooling keeps Python and
# PowerShell files in the allowed places (allowlist with reasons in tools/repo_check/checks/no_python_tooling.cpp) and
# the guarded docs free of the scripts MG-869 deleted. mg_repo_check workspace-adr replaces the deleted
# workspace_adr_check.py under its two CTest names (parity: tests/repo_check/parity/r6-293.json).
mg_add_repo_check(NAME governance.r6_no_python_tooling CHECK no-python-tooling
    PASS_REGULAR_EXPRESSION "no python tooling: OK")
mg_add_repo_check(NAME governance.r6_no_python_tooling_selftest CHECK no-python-tooling ARGS --self-test
    PASS_REGULAR_EXPRESSION "no-python-tooling self-test: OK")
# MG-317: Studio 2.0 workspace ADR (alternatives, single authority, ownership table, rules) and its negative fixture.
mg_add_repo_check(NAME governance.workspace_adr CHECK workspace-adr PASS_REGULAR_EXPRESSION "workspace_adr_check: OK")
mg_add_repo_check(NAME governance.workspace_adr_negative CHECK workspace-adr
    ARGS --adr "${PROJECT_SOURCE_DIR}/tests/fixtures/workspace/adr_negative.md" WILL_FAIL)
