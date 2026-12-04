# Per-area test list: policy (MG-652, RP-167 P4). Included by tests/CMakeLists.txt with include(), so
# CMAKE_CURRENT_SOURCE_DIR is tests/ and CMAKE_CURRENT_BINARY_DIR is the tests build directory. Moved verbatim
# from tests/CMakeLists.txt; register new tests of this area here.

# Build-policy tests in CMake script mode (no Qt, no Python).
add_test(NAME policy.qt_abi COMMAND ${CMAKE_COMMAND} -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/abi_check_test.cmake")
add_test(NAME policy.repo_hygiene COMMAND ${CMAKE_COMMAND} -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/repo_hygiene_test.cmake")
# MG-169 key-file amendment: the secret scan must reject a real-looking key and a tracked key file, and accept fakes.
add_test(NAME policy.secret_scan_negative COMMAND ${CMAKE_COMMAND} -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/secret_scan_negative
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/secret_scan_negative_test.cmake")
set_tests_properties(policy.secret_scan_negative PROPERTIES PASS_REGULAR_EXPRESSION "secret_scan_negative: OK")
