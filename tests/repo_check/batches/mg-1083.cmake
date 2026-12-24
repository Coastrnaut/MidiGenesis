# MG-1083 (family D Python tests, slice A) on MG-1082's python census: the planted cases of `mg_repo_check python-census`
# (map, slice, route and audit rules on small temporary trees). Registered in the gate again on 2026-12-24 (group 9,
# reversible lead decision under decision 446): it reads no real file, so no edit can make it fail. The real-tree run
# governance.r8_python_census stays retired since cf1b87619f (Phase 2 D3) and is run by hand (quickstart.md).
mg_add_repo_check(NAME governance.r8_python_census_selftest CHECK python-census ARGS --self-test
    PASS_REGULAR_EXPRESSION "python-census self-test: OK")
