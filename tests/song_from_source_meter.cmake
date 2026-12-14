# MG-1067 (the refactor plan F17-b): song from source in odd meters (3/4, 7/8 additive drums), pickup policy, long form and run
# limits (cancel, deadline, note limit). Qt-free; links only mg_core. Included from tests/CMakeLists.txt.

mg_test_program(mg_core_tests song_from_source_meter_check core_standalone/song_from_source_meter_check.cpp)
target_link_libraries(song_from_source_meter_check PRIVATE mg_core)
mg_apply_flags(song_from_source_meter_check)
add_test(NAME core.song_from_source_meter COMMAND mg_core_tests song_from_source_meter_check)
set_tests_properties(core.song_from_source_meter PROPERTIES PASS_REGULAR_EXPRESSION "song_from_source_meter_check: OK" TIMEOUT 600)
