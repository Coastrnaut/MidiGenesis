# Privacy and provider group (Wave 1: MG-2299, MG-2574, MG-2620, MG-2623, MG-1325, MG-1330). Included from
# tests/CMakeLists.txt. Qt-free checks of the group; planted inputs, mocks and replays only - no provider is contacted.

# MG-2299 (R8-026, extends MG-062): local request status names unavailable, slow and cancelled.
mg_test_program(mg_core_tests local_request_status_check core_standalone/local_request_status_check.cpp)
target_link_libraries(local_request_status_check PRIVATE mg_core)
mg_apply_flags(local_request_status_check)
add_test(NAME backlog.r8_026.ac01 COMMAND mg_core_tests local_request_status_check)
set_tests_properties(backlog.r8_026.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "local_request_status_check: OK" TIMEOUT 300)
