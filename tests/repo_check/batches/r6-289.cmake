# Batch plan item 289 (MG-865): owner tooling in CMake. The owner scripts live in cmake/owner/ (cmake -P); only
# docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1 (moved from scripts/owner by MG-869) stays PowerShell. Parity
# record tests/repo_check/parity/r6-289.json (full lines in .autonomy/evidence/MG-865/parity.md).
#
# Stand-in for REAPER and the test runners in governance.r6_owner_tools_cmake: records every start in a marker file so
# a dry run that starts a program is detected (standard C++ only, no window, no network).
add_executable(mg_owner_standin "${CMAKE_CURRENT_SOURCE_DIR}/repo_check/drivers/owner_standin.cpp")
mg_apply_flags(mg_owner_standin)
# MG-865: every dry run and negative path of cmake/owner/*.cmake without a DAW, device or GPU (stand-in REAPER, scratch
# Live preferences folder, empty build folder, scratch evidence root).
add_test(NAME governance.r6_owner_tools_cmake
    COMMAND ${CMAKE_COMMAND}
        "-DMG_ROOT=${PROJECT_SOURCE_DIR}"
        "-DMG_STANDIN=$<TARGET_FILE:mg_owner_standin>"
        "-DMG_WORK=${CMAKE_BINARY_DIR}/repo_check/governance.r6_owner_tools_cmake"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/repo_check/drivers/r6-289-owner-tools.cmake")
set_tests_properties(governance.r6_owner_tools_cmake PROPERTIES PASS_REGULAR_EXPRESSION "owner tools cmake: OK"
    TIMEOUT 300)
# Owner scripts check in C++ (successor of scripts/owner_scripts_check.py): CMake owner scripts portable with dry
# runs, hyperv-clean-vm.ps1 safety rules, guides current; and its planted negative cases.
mg_add_repo_check(NAME governance.owner_scripts CHECK owner-scripts PASS_REGULAR_EXPRESSION "owner_scripts_check: OK")
mg_add_repo_check(NAME governance.owner_scripts_selftest CHECK owner-scripts ARGS --self-test
    PASS_REGULAR_EXPRESSION "owner-scripts self-test: OK")
