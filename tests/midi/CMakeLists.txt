# Song files that are read into the app. Included from tests/CMakeLists.txt.

# MG-3545: song texts; the notes equal those of the program that made the format. Qt-free. Written and compiled, not run.
mg_test_program(mg_core_tests song_text_check "${CMAKE_CURRENT_LIST_DIR}/song_text_check.cpp")
target_link_libraries(song_text_check PRIVATE mg_core)
mg_apply_flags(song_text_check)
add_test(NAME midi.song_text COMMAND mg_core_tests song_text_check "${CMAKE_CURRENT_LIST_DIR}/song_text")
set_tests_properties(midi.song_text PROPERTIES PASS_REGULAR_EXPRESSION "song_text_check: OK" TIMEOUT 300)
