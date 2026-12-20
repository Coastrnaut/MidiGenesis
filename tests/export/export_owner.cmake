# MG-1530 (CAP-0175) and MG-1533 (CAP-0178): export owner checks. Included from tests/CMakeLists.txt
# (CMAKE_CURRENT_SOURCE_DIR is tests/). One mg_core_tests program, one mode per acceptance line.
set(MG_EXPORT_OWNER "${CMAKE_CURRENT_SOURCE_DIR}/export")
mg_test_program(mg_core_tests export_owner_check "${MG_EXPORT_OWNER}/export_owner_check.cpp")
target_link_libraries(export_owner_check PRIVATE mg_core)
mg_apply_flags(export_owner_check)
set(_mg_owner_work "${CMAKE_CURRENT_BINARY_DIR}/export_owner")
file(MAKE_DIRECTORY "${_mg_owner_work}")
add_test(NAME backlog.cap_0175.ac01_boundary_aware_melody_endings COMMAND mg_core_tests export_owner_check melody)
add_test(NAME backlog.cap_0175.ac02_export_plan_before_write COMMAND mg_core_tests export_owner_check plan "${_mg_owner_work}/ac02")
add_test(NAME backlog.cap_0175.ac03_track_loss_preview_two_lists COMMAND mg_core_tests export_owner_check preview)
set_tests_properties(backlog.cap_0175.ac01_boundary_aware_melody_endings backlog.cap_0175.ac02_export_plan_before_write
                     backlog.cap_0175.ac03_track_loss_preview_two_lists
                     PROPERTIES PASS_REGULAR_EXPRESSION "export_owner_check: OK" TIMEOUT 300)
add_test(NAME backlog.cap_0175.ac04_loss_summary_by_target
    COMMAND ${CMAKE_COMMAND} "-DTOOL=$<TARGET_FILE:mg_core_tests>" "-DCLI=$<TARGET_FILE:midigenesis>" "-DWORK=${_mg_owner_work}/ac04"
            -P "${MG_EXPORT_OWNER}/export_owner_summary.cmake")
set_tests_properties(backlog.cap_0175.ac04_loss_summary_by_target PROPERTIES PASS_REGULAR_EXPRESSION "export_owner_summary: OK" TIMEOUT 300)
