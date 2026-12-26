# MG-669 originality screen. Included from tests/CMakeLists.txt. Both checks are Qt-free and run in every preset
# including core-only. core.r6_screen: the report builder (midigenesis/analysis/originality_screen.h) on planted
# melodies and the opt-in bundle file originality_screen.json. mcp.r6_screen: the read-only MCP tool score.screen (links
# mg_mcp). cli.r6_studio_screen lives in tests/cli/CMakeLists.txt.
mg_test_program(mg_core_tests r6_screen_check core_standalone/r6_screen_check.cpp)
target_link_libraries(r6_screen_check PRIVATE mg_core)
mg_apply_flags(r6_screen_check)
add_test(NAME core.r6_screen COMMAND mg_core_tests r6_screen_check "${CMAKE_CURRENT_BINARY_DIR}/r6_screen_work")
set_tests_properties(core.r6_screen PROPERTIES PASS_REGULAR_EXPRESSION "r6_screen_check: OK" TIMEOUT 300)

mg_test_program(mg_core_tests r6_mcp_screen_check core_standalone/r6_mcp_screen_check.cpp)
target_link_libraries(r6_mcp_screen_check PRIVATE mg_mcp)
mg_apply_flags(r6_mcp_screen_check)
add_test(NAME mcp.r6_screen COMMAND mg_core_tests r6_mcp_screen_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(mcp.r6_screen PROPERTIES PASS_REGULAR_EXPRESSION "r6_mcp_screen_check: OK" TIMEOUT 300)
# MG-2634 (backlog.r8_361): the screen of a chosen part (--tracks with --bars) and the error-rate intervals (--uncertainty),
# through `studio screen` in process (mg_studio_cli), the detector comparison (--compare-detectors), the surface wording and
# the planted faults of the comparison and the wording.
mg_test_program(mg_core_tests screen_part2_check core_standalone/screen_part2_check.cpp)
target_link_libraries(screen_part2_check PRIVATE mg_studio_cli)
mg_apply_flags(screen_part2_check)
foreach(_mg2634 "ac01_conflict_observable;conflict" "ac02_selected_scope;scope" "ac03_surface_terminology;terms" "ac05_error_uncertainty;uncertainty"
                 "ac01_planted;planted")
    list(GET _mg2634 0 _mg2634_name)
    list(GET _mg2634 1 _mg2634_mode)
    add_test(NAME backlog.r8_361.${_mg2634_name} COMMAND mg_core_tests screen_part2_check ${_mg2634_mode} "${CMAKE_CURRENT_BINARY_DIR}/screen_part2_${_mg2634_mode}"
             "${PROJECT_SOURCE_DIR}")
    set_tests_properties(backlog.r8_361.${_mg2634_name} PROPERTIES PASS_REGULAR_EXPRESSION "screen_part2_check ${_mg2634_mode}: OK" TIMEOUT 300)
endforeach()
# MG-4007: the mode of the check through score.screen and in the exported folder.
mg_test_program(mg_core_tests mg4007_screen_mode_check core_standalone/mg4007_screen_mode_check.cpp)
target_link_libraries(mg4007_screen_mode_check PRIVATE mg_mcp)
mg_apply_flags(mg4007_screen_mode_check)
foreach(_mg4007 "mcp.screen_mode;tool" "export.bundle_screen_mode;bundle")
    list(GET _mg4007 0 _mg4007_name)
    list(GET _mg4007 1 _mg4007_case)
    add_test(NAME ${_mg4007_name} COMMAND mg_core_tests mg4007_screen_mode_check ${_mg4007_case} "${CMAKE_CURRENT_BINARY_DIR}/mg4007_${_mg4007_case}_work")
    set_tests_properties(${_mg4007_name} PROPERTIES PASS_REGULAR_EXPRESSION "mg4007_screen_mode_check ${_mg4007_case}: OK" TIMEOUT 300)
endforeach()
# MG-4009: the time grid of a reference that is given as notes, through score.screen, the core and the album report.
mg_test_program(mg_core_tests mg4009_screen_ppq_check core_standalone/mg4009_screen_ppq_check.cpp)
target_link_libraries(mg4009_screen_ppq_check PRIVATE mg_mcp)
mg_apply_flags(mg4009_screen_ppq_check)
foreach(_mg4009 "mcp.screen_reference_ppq;read" "core.screen_ppq_combined;combined" "mcp.screen_reference_ppq_named;named"
                "mcp.screen_reference_ppq_refused;refused" "core.album_screen_ppq;album")
    list(GET _mg4009 0 _mg4009_name)
    list(GET _mg4009 1 _mg4009_case)
    add_test(NAME ${_mg4009_name} COMMAND mg_core_tests mg4009_screen_ppq_check ${_mg4009_case})
    set_tests_properties(${_mg4009_name} PROPERTIES PASS_REGULAR_EXPRESSION "mg4009_screen_ppq_check ${_mg4009_case}: OK" TIMEOUT 300)
endforeach()
