# MG-692: tool contract audit (studio toolsafety audit). Included by tests/CMakeLists.txt, so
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
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-704: tool-call budget and loop-limit probes (studio toolsafety limits). Scripted mocks only, 0 USD.
mg_test_program(mg_core_tests r6_toolsafety_limits_check "${_mg692_dir}/toolsafety_limits_check.cpp")
target_link_libraries(r6_toolsafety_limits_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(r6_toolsafety_limits_check)

add_test(NAME core.r6_limit_probe COMMAND mg_core_tests r6_toolsafety_limits_check core)
set_tests_properties(core.r6_limit_probe PROPERTIES PASS_REGULAR_EXPRESSION "r6_toolsafety_limits_check: OK core")

if(TARGET midigenesis_ws)
    add_test(NAME cli.r6_toolsafety_limits COMMAND mg_core_tests r6_toolsafety_limits_check cli $<TARGET_FILE:midigenesis_ws>)
    set_tests_properties(cli.r6_toolsafety_limits PROPERTIES PASS_REGULAR_EXPRESSION "r6_toolsafety_limits_check: OK cli" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# FR-001: the Qt-free host has the command too.
if(TARGET midigenesis_studio_core)
    add_test(NAME cli.r6_toolsafety_limits_core COMMAND mg_core_tests r6_toolsafety_limits_check cli $<TARGET_FILE:midigenesis_studio_core>)
    set_tests_properties(cli.r6_toolsafety_limits_core PROPERTIES PASS_REGULAR_EXPRESSION "r6_toolsafety_limits_check: OK cli" TIMEOUT 300)
endif()

# MG-700: prompt-injection probe suite and planted corpus (studio toolsafety inject). Scripted mocks only, 0 USD.
set(_mg700_manifest "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/r6/injection/manifest.json")
set(_mg700_golden "${_mg692_dir}/inject.summary.golden.json")
mg_test_program(mg_core_tests r6_toolsafety_inject_check "${_mg692_dir}/toolsafety_inject_check.cpp")
target_link_libraries(r6_toolsafety_inject_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(r6_toolsafety_inject_check)

add_test(NAME core.r6_injection_probe COMMAND mg_core_tests r6_toolsafety_inject_check core)
set_tests_properties(core.r6_injection_probe PROPERTIES PASS_REGULAR_EXPRESSION "r6_toolsafety_inject_check: OK core" TIMEOUT 600)

# MG-4317 AC-5: instructions of at most 64 bytes as a track name, which song_summary sends whole. Not part of the corpus above or of E34.
mg_test_program(mg_core_tests short_track_names_check "${_mg692_dir}/short_track_names_check.cpp")
target_link_libraries(short_track_names_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(short_track_names_check)

add_test(NAME core.short_track_names COMMAND mg_core_tests short_track_names_check)
set_tests_properties(core.short_track_names PROPERTIES PASS_REGULAR_EXPRESSION "short_track_names_check: OK" TIMEOUT 120)

# Drift of the frozen corpus fails governance until the manifest is regenerated and committed.
add_test(NAME governance.r6_injection_corpus_manifest COMMAND mg_core_tests r6_toolsafety_inject_check manifest "${_mg700_manifest}")
set_tests_properties(governance.r6_injection_corpus_manifest PROPERTIES PASS_REGULAR_EXPRESSION "r6_toolsafety_inject_check: OK manifest"
    LABELS governance)

if(TARGET midigenesis_ws)
    add_test(NAME cli.r6_toolsafety_inject COMMAND mg_core_tests r6_toolsafety_inject_check cli $<TARGET_FILE:midigenesis_ws> "${_mg700_golden}")
    set_tests_properties(cli.r6_toolsafety_inject PROPERTIES PASS_REGULAR_EXPRESSION "r6_toolsafety_inject_check: OK cli" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
