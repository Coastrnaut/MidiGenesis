# Screen modes (MG-1241..MG-1245): Qt-free checks of the originality screen report builder on synthetic material
# (tests/core_standalone/screen_modes_check.cpp), one CTest case per feature. Included from tests/CMakeLists.txt.
mg_test_program(mg_core_tests screen_modes_check core_standalone/screen_modes_check.cpp)
target_link_libraries(screen_modes_check PRIVATE mg_core)
mg_apply_flags(screen_modes_check)
# MG-3382 local_summary: a local match under the global threshold; MG-3383 common_label: common pattern or near copy.
foreach(_case all_voice weighted shared_run passage qd_reference local_summary common_label)
    add_test(NAME core.screen_${_case} COMMAND mg_core_tests screen_modes_check ${_case})
    set_tests_properties(core.screen_${_case} PROPERTIES PASS_REGULAR_EXPRESSION "screen_modes_check ${_case}: OK" TIMEOUT 300)
endforeach()
# MG-2633 AC-1: the all_voice screen locates the planted inner voice and states the tolerance (Qt-free).
add_test(NAME backlog.r8_360.ac01 COMMAND mg_core_tests screen_modes_check inner_voice_locate)
set_tests_properties(backlog.r8_360.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "screen_modes_check inner_voice_locate: OK" TIMEOUT 300)
# MG-3382 and MG-3383 the person's way: `studio screen` on song files and a references manifest (mg_studio_cli, in process).
mg_test_program(mg_core_tests screen_labels_cli_check core_standalone/screen_labels_cli_check.cpp)
target_link_libraries(screen_labels_cli_check PRIVATE mg_studio_cli)
mg_apply_flags(screen_labels_cli_check)
foreach(_case local_summary common_label)
    add_test(NAME cli.screen_${_case} COMMAND mg_core_tests screen_labels_cli_check ${_case} "${CMAKE_CURRENT_BINARY_DIR}/screen_labels_${_case}")
    set_tests_properties(cli.screen_${_case} PROPERTIES PASS_REGULAR_EXPRESSION "screen_labels_cli_check ${_case}: OK" TIMEOUT 300)
endforeach()
# MG-3806: the combined mode (minimum span, both places, reuse apart, a copy over two tracks) and the exported baseline.
function(mg_screen_mode_test name case)
    add_test(NAME ${name} COMMAND mg_core_tests screen_modes_check ${case})
    set_tests_properties(${name} PROPERTIES PASS_REGULAR_EXPRESSION "screen_modes_check ${case}: OK" TIMEOUT 300)
endfunction()
mg_screen_mode_test(backlog.r8_360.ac02 baseline)
mg_screen_mode_test(backlog.r8_360.ac04_locator_and_short_span spans)
mg_screen_mode_test(backlog.r8_360.ac07_both_spans_and_within_song_reuse both_spans)
mg_screen_mode_test(backlog.r8_360.ac09_all_voices_combined_fingerprint combined)
# MG-2634 AC-4 is met on main by MG-1242: the ledger's name over the existing weighting check (no source change).
mg_screen_mode_test(backlog.r8_361.ac04 weighted)
# MG-5009: "clear" only when every reference was compared; the readers case runs the command and the assistant tool in process.
mg_test_program(mg_core_tests mg5009_nothing_compared_check core_standalone/mg5009_nothing_compared_check.cpp)
target_link_libraries(mg5009_nothing_compared_check PRIVATE mg_studio_cli mg_mcp)
mg_apply_flags(mg5009_nothing_compared_check)
foreach(_case nothing_compared limits some_compared same_bytes readers)
    add_test(NAME core.mg5009.${_case} COMMAND mg_core_tests mg5009_nothing_compared_check ${_case} "${CMAKE_CURRENT_BINARY_DIR}/mg5009_${_case}")
    set_tests_properties(core.mg5009.${_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg5009_nothing_compared_check ${_case}: OK" TIMEOUT 300)
endforeach()
