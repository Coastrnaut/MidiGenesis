# MG-2269: the brief's optional chord progression (brief field, per-bar comparison with the plan's chords; notes only) and
# the MG-1966 declaration comparison before compile. Included from tests/CMakeLists.txt. Qt-free.
mg_test_program(mg_core_tests brief_progression_check core_standalone/brief_progression_check.cpp)
target_link_libraries(brief_progression_check PRIVATE mg_core)
mg_apply_flags(brief_progression_check)
add_test(NAME core.brief_progression_field COMMAND mg_core_tests brief_progression_check field)
add_test(NAME backlog.cap_0627.ac01_brief_progression_per_bar COMMAND mg_core_tests brief_progression_check progression)
add_test(NAME backlog.cap_0627.ac02_plan_declaration_matches_brief_before_compile COMMAND mg_core_tests brief_progression_check declarations)
set_tests_properties(core.brief_progression_field backlog.cap_0627.ac01_brief_progression_per_bar
                     backlog.cap_0627.ac02_plan_declaration_matches_brief_before_compile
                     PROPERTIES PASS_REGULAR_EXPRESSION "brief_progression_check: OK" TIMEOUT 300)
# The person's way: `midigenesis mgl validate PLAN --brief BRIEF` names the bar, and the plan is mended with that line.
add_test(NAME cli.mgl_brief_progression_user_path COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
         "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/brief_progression_user_path" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_brief_progression_user_path.cmake")
set_tests_properties(cli.mgl_brief_progression_user_path PROPERTIES PASS_REGULAR_EXPRESSION "mgl_brief_progression_user_path: OK" TIMEOUT 300)
