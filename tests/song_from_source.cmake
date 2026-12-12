# MG-1066 (Round 8 F17-a): song from an 8-bar source (protected copy, role dropout, transitions, diagnosis, three-arm
# baseline). Qt-free; links only mg_core. Included from tests/CMakeLists.txt.

mg_test_program(mg_core_tests song_from_source_check core_standalone/song_from_source_check.cpp)
target_link_libraries(song_from_source_check PRIVATE mg_core)
mg_apply_flags(song_from_source_check)
add_test(NAME core.song_from_source COMMAND mg_core_tests song_from_source_check)
set_tests_properties(core.song_from_source PROPERTIES PASS_REGULAR_EXPRESSION "song_from_source_check: OK" TIMEOUT 600)
