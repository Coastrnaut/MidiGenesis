# MG-1140 (Round 8, b5 sections 5.1-5.4): BS.1770-5 integrated loudness on planted buffers (b5 tests 16-22; label
# `listen`, offline). Included from tests/CMakeLists.txt.
mg_test_program(mg_core_tests loudness_bs1770_check "${CMAKE_CURRENT_SOURCE_DIR}/export/loudness/test_loudness_bs1770.cpp")
target_link_libraries(loudness_bs1770_check PRIVATE mg_core)
mg_apply_flags(loudness_bs1770_check)
add_test(NAME listen.loudness_bs1770 COMMAND mg_core_tests loudness_bs1770_check)
set_tests_properties(listen.loudness_bs1770 PROPERTIES TIMEOUT 120 LABELS listen)
