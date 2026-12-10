# MG-1140 (Round 8, b5 Revision 3 listening packet): Qt-free unit checks of the draw, excerpt and sheet code (label
# `listen`, offline, no holdout path). Included from tests/CMakeLists.txt.
set(MG_LISTEN_ANALYSIS "${CMAKE_CURRENT_SOURCE_DIR}/analysis/listening")
mg_test_program(mg_core_tests listening_draw_check "${MG_LISTEN_ANALYSIS}/test_listening_draw.cpp")
target_link_libraries(listening_draw_check PRIVATE mg_core)
mg_apply_flags(listening_draw_check)
add_test(NAME listen.draw_unit COMMAND mg_core_tests listening_draw_check unit)
# Agreement with research's draw_codes.py golden fixture (research commits it; the format is in test_listening_draw.cpp).
# Exit 77 (skipped, never a pass) while the fixture is absent. Judged by exit code, no pass expression.
add_test(NAME listen.draw_oracle COMMAND mg_core_tests listening_draw_check oracle
    "${MG_LISTEN_ANALYSIS}/fixtures/draw_codes")
set_tests_properties(listen.draw_unit listen.draw_oracle PROPERTIES TIMEOUT 120 LABELS listen)
set_tests_properties(listen.draw_oracle PROPERTIES SKIP_RETURN_CODE 77)
# S3: excerpt start and section at the start bar (b5 tests 3, 23); excerpt audio, fades, gain and G7 fade-in
# measurement (b5 tests 4-7; per-check numbers in the log).
mg_test_program(mg_core_tests listening_excerpt_check "${MG_LISTEN_ANALYSIS}/test_listening_excerpt.cpp")
target_link_libraries(listening_excerpt_check PRIVATE mg_core)
mg_apply_flags(listening_excerpt_check)
add_test(NAME listen.excerpt_start COMMAND mg_core_tests listening_excerpt_check)
mg_test_program(mg_core_tests blind_listening_ext_check "${MG_LISTEN_ANALYSIS}/test_blind_listening_ext.cpp")
target_link_libraries(blind_listening_ext_check PRIVATE mg_core)
mg_apply_flags(blind_listening_ext_check)
add_test(NAME listen.excerpt_audio COMMAND mg_core_tests blind_listening_ext_check)
set_tests_properties(listen.excerpt_start listen.excerpt_audio PROPERTIES TIMEOUT 300 LABELS listen)
