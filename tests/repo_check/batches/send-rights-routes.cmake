# MG-4036: every source file that builds a provider chain carries a send-rights marker (material, checked-by or
# no-opened-song). One batch file per feature, globbed by tests/repo_check/CMakeLists.txt.
mg_add_repo_check(NAME governance.send_rights_routes CHECK send-rights-routes
    PASS_REGULAR_EXPRESSION "send-rights-routes: OK files=")
mg_add_repo_check(NAME governance.send_rights_routes_selftest CHECK send-rights-routes ARGS --self-test
    PASS_REGULAR_EXPRESSION "send-rights-routes self-test: OK")
