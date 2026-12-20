# MG-1530 (CAP-0175) and MG-1533 (CAP-0178): export owner checks. Included from tests/CMakeLists.txt
# (CMAKE_CURRENT_SOURCE_DIR is tests/). One mg_core_tests program, one mode per acceptance line.
set(MG_EXPORT_OWNER "${CMAKE_CURRENT_SOURCE_DIR}/export")
mg_test_program(mg_core_tests export_owner_check "${MG_EXPORT_OWNER}/export_owner_check.cpp" "${MG_EXPORT_OWNER}/independent_reader.cpp")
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
# MG-1533 (CAP-0178)
add_test(NAME backlog.cap_0178.ac01_controller_ramp_monotonic COMMAND mg_core_tests export_owner_check ramp)
# The MIDI half of AC-2 is also backlog.cap_0178.ac02_ai_marks_round_trip (tests/core, midi_round_trip_check ai_mark).
add_test(NAME backlog.cap_0178.ac02_ai_marks_round_trip.both_formats COMMAND mg_core_tests export_owner_check marks "${_mg_owner_work}/c178_ac02")
add_test(NAME backlog.cap_0178.ac03_tempo_drop_classed_audible COMMAND mg_core_tests export_owner_check tempo "${_mg_owner_work}/c178_ac03")
add_test(NAME backlog.cap_0178.ac04_losses_confirmed_by_independent_reader COMMAND mg_core_tests export_owner_check reader "${_mg_owner_work}/c178_ac04")
add_test(NAME backlog.cap_0178.ac05_report_view_matches_json COMMAND mg_core_tests export_owner_check rows "${_mg_owner_work}/c178_ac05")
add_test(NAME backlog.cap_0178.ac07_lost_top_voice_accent_listed COMMAND mg_core_tests export_owner_check accent "${_mg_owner_work}/c178_ac07")
set_tests_properties(backlog.cap_0178.ac01_controller_ramp_monotonic backlog.cap_0178.ac02_ai_marks_round_trip.both_formats
                     backlog.cap_0178.ac03_tempo_drop_classed_audible backlog.cap_0178.ac04_losses_confirmed_by_independent_reader
                     backlog.cap_0178.ac05_report_view_matches_json backlog.cap_0178.ac07_lost_top_voice_accent_listed
                     PROPERTIES PASS_REGULAR_EXPRESSION "export_owner_check: OK" TIMEOUT 300)
add_test(NAME backlog.cap_0178.ac06_register_check_reported_on_export
    COMMAND ${CMAKE_COMMAND} "-DTOOL=$<TARGET_FILE:mg_core_tests>" "-DCLI=$<TARGET_FILE:midigenesis>" "-DWORK=${_mg_owner_work}/c178_ac06"
            -P "${MG_EXPORT_OWNER}/export_owner_register.cmake")
set_tests_properties(backlog.cap_0178.ac06_register_check_reported_on_export PROPERTIES PASS_REGULAR_EXPRESSION "export_owner_register: OK" TIMEOUT 300)
