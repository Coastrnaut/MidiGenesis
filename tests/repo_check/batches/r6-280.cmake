# Batch plan item 280 (MG-862): metric validity table, role toolsets doc and DAW report comparers; parity record
# tests/repo_check/parity/r6-280.json (full lines in .autonomy/evidence/MG-862/parity.md).
# MG-646 (R6-006): tests/resources/generated/engineering/rounds/round6/metric-validity.md equals the table rendered from
# docs/metrics/metric-registry.json, every validity card is complete, seven planted self-checks (was
# scripts/metric_validity_table.py).
mg_add_repo_check(NAME governance.r6_metric_validity_table CHECK metric-validity-table ARGS check
    PASS_REGULAR_EXPRESSION "metric validity table: OK")
set_tests_properties(governance.r6_metric_validity_table PROPERTIES TIMEOUT 120)
# MG-611: tests/resources/generated/engineering/rounds/round4/role-toolsets.md equals the document generated from the core role tool
# table (was scripts/role_toolsets_doc.py). The batch driver runs `mg_core_tests role_tool_use_check --json` through
# execute_process and passes the saved table to the subcommand; the registration joins MG_REPO_CHECK_REGISTRATIONS so
# governance.r6_repo_check_batch_parity sees it.
add_test(NAME core.role_toolsets_doc
    COMMAND ${CMAKE_COMMAND}
        "-DMG_RC_EXE=$<TARGET_FILE:mg_repo_check>"
        "-DMG_RC_ROOT=${PROJECT_SOURCE_DIR}"
        "-DMG_RC_TOOL=$<TARGET_FILE:mg_core_tests>"
        "-DMG_RC_WORK=${CMAKE_BINARY_DIR}/repo_check/core.role_toolsets_doc"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/repo_check/drivers/r6-280-role-toolsets.cmake")
set_tests_properties(core.role_toolsets_doc PROPERTIES PASS_REGULAR_EXPRESSION "role toolsets doc: OK" TIMEOUT 300)
set_property(GLOBAL APPEND PROPERTY MG_REPO_CHECK_REGISTRATIONS "core.role_toolsets_doc\trole-toolsets-doc")
# MG-104/MG-295/MG-526: committed REAPER import reports vs the independent SMF reader of the file-format oracles (no
# REAPER needed; was scripts/daw/reaper_report_compare.py). MG-1142: without the local evidence it prints NOT RUN and exits
# 77, a CTest skip (Not Run), never a pass.
mg_add_repo_check(NAME governance.daw_reaper_reports CHECK daw-reaper-reports
    ARGS "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-104"
    PASS_REGULAR_EXPRESSION "daw_reaper_reports: OK" SKIP_RETURN_CODE 77)
# MG-295/MG-104/MG-526: committed Ableton Live import reports vs the independent SMF reader (no Live needed; runs
# without reports are reported as pending, never as agreement; was scripts/daw/ableton_report_compare.py). MG-1142: a
# missing evidence folder, or no run with Live reports, prints NOT RUN and exits 77 (Not Run), never OK.
mg_add_repo_check(NAME governance.daw_ableton_reports CHECK daw-ableton-reports
    ARGS "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-295"
    PASS_REGULAR_EXPRESSION "daw_ableton_reports: OK" SKIP_RETURN_CODE 77)
