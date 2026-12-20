# Group G005 (experiment runner). MG-2096: check-package refuses test-only libraries (Qt test, GoogleTest, GoogleMock,
# Catch2, Boost.Test); the planted cases run in the check's own self-test.
mg_add_repo_check(NAME backlog.cap_0490b.ac01_refuse_test_dll_in_package CHECK check-package ARGS --self-test
    PASS_REGULAR_EXPRESSION "check-package self-test: OK")
