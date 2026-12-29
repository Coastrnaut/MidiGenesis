# Group G005 (experiment runner). MG-2096: check-package refuses test-only libraries (Qt test, GoogleTest, GoogleMock,
# Catch2, Boost.Test); the planted cases run in the check's own self-test.
mg_add_repo_check(NAME backlog.cap_0490b.ac01_refuse_test_dll_in_package CHECK check-package ARGS --self-test
    PASS_REGULAR_EXPRESSION "check-package self-test: OK")
add_test(NAME backlog.cap_0490b.ac01_refuse_test_dll_in_zip COMMAND ${CMAKE_COMMAND} "-DTOOL=$<TARGET_FILE:mg_repo_check>" "-DREPO=${PROJECT_SOURCE_DIR}"
    "-DWORK=${CMAKE_BINARY_DIR}/repo_check/package_zip" -P "${PROJECT_SOURCE_DIR}/tests/repo_check/package_zip_test_dll.cmake")
set_tests_properties(backlog.cap_0490b.ac01_refuse_test_dll_in_zip PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "package_zip_test_dll: OK")
