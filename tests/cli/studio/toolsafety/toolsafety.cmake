# MG-692 (R6-113): tool contract audit (studio toolsafety audit). Included by tests/CMakeLists.txt, so
# CMAKE_CURRENT_SOURCE_DIR is tests/. Offline, in process; the golden census is committed beside this file.
set(_mg692_dir "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/toolsafety")
set(_mg692_golden "${_mg692_dir}/census.golden.json")

mg_test_program(mg_core_tests r6_toolsafety_audit_check "${_mg692_dir}/toolsafety_audit_check.cpp")
target_link_libraries(r6_toolsafety_audit_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(r6_toolsafety_audit_check)

add_test(NAME core.r6_tool_contract_audit COMMAND mg_core_tests r6_toolsafety_audit_check core)
set_tests_properties(core.r6_tool_contract_audit PROPERTIES PASS_REGULAR_EXPRESSION "r6_toolsafety_audit_check: OK core")

# Drift of the reachable tool surface fails governance until the golden census is regenerated and committed.
add_test(NAME governance.r6_role_subset_census COMMAND mg_core_tests r6_toolsafety_audit_check census "${_mg692_golden}")
set_tests_properties(governance.r6_role_subset_census PROPERTIES PASS_REGULAR_EXPRESSION "r6_toolsafety_audit_check: OK census"
    LABELS governance)

if(TARGET midigenesis_ws)
    add_test(NAME cli.r6_toolsafety_audit COMMAND mg_core_tests r6_toolsafety_audit_check cli $<TARGET_FILE:midigenesis_ws> "${_mg692_golden}")
    set_tests_properties(cli.r6_toolsafety_audit PROPERTIES PASS_REGULAR_EXPRESSION "r6_toolsafety_audit_check: OK cli" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
