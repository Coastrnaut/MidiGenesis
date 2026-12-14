# the refactor plan MG-1084 (F35-C, refactor group F35-AC05): the no-Python policy check. Only its planted self-test is registered now; the
# tree test governance.r8_no_python is registered in the change where it passes on the tree, after every predecessor
# retirement (MG-1083, MG-1085), FR-009.
mg_add_repo_check(NAME governance.r8_no_python_selftest CHECK python-policy ARGS --self-test
    PASS_REGULAR_EXPRESSION "python-policy self-test: OK")
