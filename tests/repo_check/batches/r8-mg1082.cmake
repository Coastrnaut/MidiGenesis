# Round 8 MG-1082 (F35-A, group G18; round8/mg-1081-1085-realrun): per-script Python census, MG-965 reconciliation
# record and thin-wrapper retention tags (refactor group F35-AC01). One batch file per feature, globbed by
# tests/repo_check/CMakeLists.txt, so no shared registration list is edited.
mg_add_repo_check(NAME governance.r8_python_census CHECK python-census
    PASS_REGULAR_EXPRESSION "python census: OK")
mg_add_repo_check(NAME governance.r8_python_census_selftest CHECK python-census ARGS --self-test
    PASS_REGULAR_EXPRESSION "python-census self-test: OK")
