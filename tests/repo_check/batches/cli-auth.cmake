# MG-1223 (Claude Code CLI backend, group D): CLI backend code never passes --bare, reads or copies API-key
# variables, or opens Claude Code's credential file (owner amendment 2026-12-11, Q6). One batch file per feature, globbed
# by tests/repo_check/CMakeLists.txt, so no shared registration list is edited.
mg_add_repo_check(NAME governance.cli_auth CHECK cli-auth
    PASS_REGULAR_EXPRESSION "cli-auth: OK files=")
mg_add_repo_check(NAME governance.cli_auth_selftest CHECK cli-auth ARGS --self-test
    PASS_REGULAR_EXPRESSION "cli-auth self-test: OK")
set_tests_properties(governance.cli_auth governance.cli_auth_selftest PROPERTIES LABELS governance)
