# How a full song ended (Qt-free, scripted mock provider). Included from tests/CMakeLists.txt.
# MG-4432: missing parts are named and a song with a hole is never complete.
mg_test_program(mg_core_tests missing_parts_check orchestration/song_outcome/missing_parts_check.cpp)
target_link_libraries(missing_parts_check PRIVATE mg_core)
mg_apply_flags(missing_parts_check)
add_test(NAME core.full_song_missing_parts COMMAND mg_core_tests missing_parts_check)
set_tests_properties(core.full_song_missing_parts PROPERTIES PASS_REGULAR_EXPRESSION "missing_parts_check: OK" TIMEOUT 300)

# MG-1370: a declined request ends the song: no retry, no further request, the declined part named.
mg_test_program(mg_core_tests refusal_stop_check orchestration/song_outcome/refusal_stop_check.cpp)
target_link_libraries(refusal_stop_check PRIVATE mg_core)
mg_apply_flags(refusal_stop_check)
add_test(NAME backlog.cap_0084.ac01_full_song COMMAND mg_core_tests refusal_stop_check)
set_tests_properties(backlog.cap_0084.ac01_full_song PROPERTIES
    PASS_REGULAR_EXPRESSION "refusal_stop_check: OK" TIMEOUT 300)

# MG-1592: paused work is shown apart from failed work, per section.
mg_test_program(mg_core_tests paused_or_failed_check orchestration/song_outcome/paused_or_failed_check.cpp)
target_link_libraries(paused_or_failed_check PRIVATE mg_core)
mg_apply_flags(paused_or_failed_check)
add_test(NAME backlog.cap_0216.ac01_separate_paused_work_failed_composit COMMAND mg_core_tests paused_or_failed_check)
set_tests_properties(backlog.cap_0216.ac01_separate_paused_work_failed_composit PROPERTIES
    PASS_REGULAR_EXPRESSION "paused_or_failed_check: OK" TIMEOUT 300)
