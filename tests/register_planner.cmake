# MG-638 Whole-mix register planner. Included from tests/CMakeLists.txt. The Qt-free check links only mg_core
# and runs in every preset including core-only; the CLI smoke tests run the Release/Debug `midigenesis` binary; the
# studio dialog test is picked up by the tests/gui glob.

mg_test_program(mg_core_tests register_planner_check core_standalone/register_planner_check.cpp)
target_link_libraries(register_planner_check PRIVATE mg_core)
mg_apply_flags(register_planner_check)
add_test(NAME core.register_planner COMMAND mg_core_tests register_planner_check "${MG_FIXTURE_DIR}/mgl/register_planner")
set_tests_properties(core.register_planner PROPERTIES PASS_REGULAR_EXPRESSION "register_planner_check: OK" TIMEOUT 600)

# CLI: report on the crowded fixture; refusal to overwrite the input plan (exit 5, registers.same_path).
add_test(NAME cli.mgl_registers COMMAND midigenesis mgl registers "${MG_FIXTURE_DIR}/mgl/register_planner/crowded.mgl" --seeds 1)
set_tests_properties(cli.mgl_registers PROPERTIES PASS_REGULAR_EXPRESSION "collisions before=[0-9.]+ after=[0-9.]+ chosen=[a-z_]+ changed=yes" TIMEOUT 300)
add_test(NAME cli.mgl_registers_same_path COMMAND midigenesis mgl registers "${MG_FIXTURE_DIR}/mgl/register_planner/crowded.mgl" --seeds 1
         --out "${MG_FIXTURE_DIR}/mgl/register_planner/crowded.mgl")
set_tests_properties(cli.mgl_registers_same_path PROPERTIES WILL_FAIL TRUE TIMEOUT 300)
add_test(NAME cli.mgl_registers_same_path_message COMMAND midigenesis mgl registers "${MG_FIXTURE_DIR}/mgl/register_planner/crowded.mgl" --seeds 1
         --out "${MG_FIXTURE_DIR}/mgl/register_planner/../register_planner/crowded.mgl")
set_tests_properties(cli.mgl_registers_same_path_message PROPERTIES PASS_REGULAR_EXPRESSION "registers.same_path" TIMEOUT 300)

# MG-2591: the text report lists realised collisions per section of the current plan.
add_test(NAME cli.mgl_registers_sections COMMAND midigenesis mgl registers "${MG_FIXTURE_DIR}/mgl/register_planner/crowded.mgl" --seeds 1)
set_tests_properties(cli.mgl_registers_sections PROPERTIES PASS_REGULAR_EXPRESSION "section VERSE notes=[0-9]+ colliding=[0-9]+ rate=" TIMEOUT 300)
