# Round 8 group G1 governance tools (round8/mg-1000-1004-governance). One batch file per group, globbed by
# tests/repo_check/CMakeLists.txt, so the group edits no shared registration list.
# MG-1000 (R8F01-AC03, R8F01-AC04): MG-769 passes only on its original T015-T023 and committed freeze records, with a
# distinct successor (freeze-pass); the typed owner authority matrix tests/governance/r8/authority.json is evaluated
# before and after X06 (authority-matrix).
mg_add_repo_check(NAME governance.r8_freeze_pass CHECK freeze-pass
    PASS_REGULAR_EXPRESSION "freeze pass: OK")
mg_add_repo_check(NAME governance.r8_freeze_pass_selftest CHECK freeze-pass ARGS --self-test
    PASS_REGULAR_EXPRESSION "freeze-pass self-test: OK")
mg_add_repo_check(NAME governance.r8_authority_matrix CHECK authority-matrix
    PASS_REGULAR_EXPRESSION "authority matrix: OK")
mg_add_repo_check(NAME governance.r8_authority_matrix_selftest CHECK authority-matrix ARGS --self-test
    PASS_REGULAR_EXPRESSION "authority-matrix self-test: OK")
