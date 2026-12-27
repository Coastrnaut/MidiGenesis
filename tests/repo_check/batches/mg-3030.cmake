# MG-3030 (specs/3030-mg-3030-cap-gui-studio-studio-screen-eng): no studio panel is left where a person can never open
# it. mg_repo_check panels-docked (tools/repo_check/checks/panels_docked.cpp) fails on a src/gui header comment that
# says "not docked yet" and on a *Panel class that no other studio source builds; the self-test runs six planted trees.
mg_add_repo_check(NAME governance.panels_docked CHECK panels-docked
    PASS_REGULAR_EXPRESSION "panels docked: [0-9]+ panels, [0-9]+ headers, 0 findings")
mg_add_repo_check(NAME governance.panels_docked_selftest CHECK panels-docked ARGS --self-test
    PASS_REGULAR_EXPRESSION "panels-docked self-test: OK")
