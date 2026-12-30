# MG-611: tests/resources/generated/engineering/rounds/round4/role-toolsets.md equals the document generated from the core role tool
# table (was scripts/role_toolsets_doc.py). The batch driver runs `mg_core_tests role_tool_use_check --json` through
# execute_process and passes the saved table to the subcommand; the registration joins MG_REPO_CHECK_REGISTRATIONS, the list
# that `mg_repo_check batch-parity` reads (run by hand since 2026-12-15).
add_test(NAME core.role_toolsets_doc
    COMMAND ${CMAKE_COMMAND}
        "-DMG_RC_EXE=$<TARGET_FILE:mg_repo_check>"
        "-DMG_RC_ROOT=${PROJECT_SOURCE_DIR}"
        "-DMG_RC_TOOL=$<TARGET_FILE:mg_core_tests>"
        "-DMG_RC_WORK=${CMAKE_BINARY_DIR}/repo_check/core.role_toolsets_doc"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/repo_check/drivers/r6-280-role-toolsets.cmake")
set_tests_properties(core.role_toolsets_doc PROPERTIES PASS_REGULAR_EXPRESSION "role toolsets doc: OK" TIMEOUT 300)
set_property(GLOBAL APPEND PROPERTY MG_REPO_CHECK_REGISTRATIONS "core.role_toolsets_doc\trole-toolsets-doc")
