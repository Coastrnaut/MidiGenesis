# MG-1066 (the refactor plan F17-a): song from an 8-bar source (protected copy, role dropout, transitions, diagnosis, three-arm
# baseline). Qt-free; links only mg_core. Included from tests/CMakeLists.txt.
# The same version as the top-level CMakeLists.txt, so the include changes no policy; it is here because the cmake -P
# script tests/cli/song_from_source.cmake has the same file name (governance.cmake_script_policy matches by name).
cmake_minimum_required(VERSION 3.25)

mg_test_program(mg_core_tests song_from_source_check core_standalone/song_from_source_check.cpp)
target_link_libraries(song_from_source_check PRIVATE mg_core)
mg_apply_flags(song_from_source_check)
add_test(NAME core.song_from_source COMMAND mg_core_tests song_from_source_check)
set_tests_properties(core.song_from_source PROPERTIES PASS_REGULAR_EXPRESSION "song_from_source_check: OK" TIMEOUT 600)

# MG-1418: the transitions switch: off equals the all-"none" plan byte for byte, on against off differs only inside the
# transition windows, planted seed change rejected, report lines and a clean diagnosis. Written and compiled; run in the
# owner's final test run (2026-12-12 direction).
mg_test_program(mg_core_tests transitions_toggle_check core_standalone/transitions_toggle_check.cpp)
target_link_libraries(transitions_toggle_check PRIVATE mg_core)
mg_apply_flags(transitions_toggle_check)
add_test(NAME core.arrangement.transitions_toggle COMMAND mg_core_tests transitions_toggle_check)
set_tests_properties(core.arrangement.transitions_toggle PROPERTIES PASS_REGULAR_EXPRESSION "transitions_toggle_check: OK" TIMEOUT 300)
