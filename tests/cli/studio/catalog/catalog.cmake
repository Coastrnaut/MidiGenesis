# MG-684 (R6-062): the machine-readable studio command catalog. One Qt-free check program (mg_core_tests runner, links
# mg_studio_cli) with five modes; included by tests/CMakeLists.txt, so CMAKE_CURRENT_SOURCE_DIR is tests/.
# Regenerate docs/lab/reference/cli/command-catalog.md (with the other studio catalogs) after registering a studio
# command: cmake -DCLASS=catalogs "-DREASON=TEXT" -P cmake/goldens_update.cmake (C7); the page alone:
#   mg_core_tests r6_studio_catalog_check docs docs/lab/reference/cli/command-catalog.md --write
set(_mg_r6_cat_dir "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/catalog")
mg_test_program(mg_core_tests r6_studio_catalog_check "${_mg_r6_cat_dir}/catalog_check.cpp")
target_link_libraries(r6_studio_catalog_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(r6_studio_catalog_check)

# Catalog completeness against the registration table (in process; every preset, the core-only one included).
add_test(NAME core.r6_studio_catalog_schema COMMAND mg_core_tests r6_studio_catalog_check schema
         "${PROJECT_SOURCE_DIR}/docs/cli/schema/studio-catalog.schema.json" "${MG_FIXTURE_DIR}/mgl/valid/reference_plan.json"
         "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_catalog_schema")
set_tests_properties(core.r6_studio_catalog_schema PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_catalog_check: OK")

# Generated page and experiment coverage (build-independent governance checks; excluded from the core-only presets).
add_test(NAME governance.r6_studio_catalog_docs COMMAND mg_core_tests r6_studio_catalog_check docs
         "${PROJECT_SOURCE_DIR}/docs/lab/reference/cli/command-catalog.md")
# MG-916: the evidence pack's CLI reference from the same catalog (written by the goldens catalogs class).
add_test(NAME governance.r6_studio_cli_reference COMMAND mg_core_tests r6_studio_catalog_check cli_reference
         "${PROJECT_SOURCE_DIR}/docs/lab/engineering/rounds/round6/evidence-release/cli.md")
set_tests_properties(governance.r6_studio_cli_reference PROPERTIES LABELS governance
                     PASS_REGULAR_EXPRESSION "r6_studio_catalog_check: OK cli_reference")
add_test(NAME governance.r6_studio_catalog_covers_entries COMMAND mg_core_tests r6_studio_catalog_check covers
         "${PROJECT_SOURCE_DIR}" "${_mg_r6_cat_dir}/planted" --report "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_catalog_covers.txt")
set_tests_properties(governance.r6_studio_catalog_docs governance.r6_studio_catalog_covers_entries PROPERTIES
    PASS_REGULAR_EXPRESSION "r6_studio_catalog_check: OK")
set_property(TEST governance.r6_studio_catalog_docs APPEND PROPERTY LABELS generated-staleness)  # cmake/regen_generated.cmake

# Both hosts through their executables.
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    add_test(NAME cli.r6_studio_help_json COMMAND mg_core_tests r6_studio_catalog_check help_json
             $<TARGET_FILE:midigenesis_ws> $<TARGET_FILE:midigenesis_studio_core> "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_help_json")
    add_test(NAME cli.r6_studio_catalog_sufficiency COMMAND mg_core_tests r6_studio_catalog_check sufficiency
             $<TARGET_FILE:midigenesis_ws> $<TARGET_FILE:midigenesis_studio_core> "${MG_FIXTURE_DIR}/mgl/valid/reference_plan.json"
             "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_catalog_sufficiency")
    # MG-872: the keys commands run against an isolated credential prefix and a scratch ledger, never the person's.
    set_tests_properties(cli.r6_studio_help_json cli.r6_studio_catalog_sufficiency PROPERTIES
        PASS_REGULAR_EXPRESSION "r6_studio_catalog_check: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;MIDIGENESIS_KEYRING_TEST_PREFIX=MidiGenesis/test/catalog-sufficiency/ring/;MIDIGENESIS_KEYRING_TEST_LEDGER=${CMAKE_CURRENT_BINARY_DIR}/r6_studio_catalog_sufficiency_keyring.json")
endif()
