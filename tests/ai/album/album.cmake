# MG-1235: album shared-bible arm (CTest ai.album_bible_arm). Included by tests/CMakeLists.txt. A recording mock
# provider and a planted two-song brief written for the test; 0 real sends; 0 USD.
set(_mg1235_dir "${CMAKE_CURRENT_SOURCE_DIR}/ai/album")
mg_test_program(mg_core_tests album_bible_arm_check "${_mg1235_dir}/album_bible_arm_check.cpp")
target_link_libraries(album_bible_arm_check PRIVATE mg_core)
mg_apply_flags(album_bible_arm_check)

add_test(NAME ai.album_bible_arm COMMAND mg_core_tests album_bible_arm_check)
set_tests_properties(ai.album_bible_arm PROPERTIES PASS_REGULAR_EXPRESSION "album_bible_arm_check: OK" TIMEOUT 120 LABELS ai)
