# MG-738 (R6-072): studio CLI guide and experiment cookbook. Included by tests/CMakeLists.txt, so
# CMAKE_CURRENT_SOURCE_DIR is tests/. Qt-free program; the recipes run offline (mock provider and replay only, 0 USD).
set(_mg738_dir "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/docs")
mg_test_program(mg_core_tests r6_cli_docs_check "${_mg738_dir}/docs_check.cpp")
target_link_libraries(r6_cli_docs_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(r6_cli_docs_check)

# The guide (docs/cli/README.md) against the command table; the cookbook's families, command names and providers.
add_test(NAME governance.r6_cli_docs COMMAND mg_core_tests r6_cli_docs_check docs "${PROJECT_SOURCE_DIR}")
set_tests_properties(governance.r6_cli_docs PROPERTIES PASS_REGULAR_EXPRESSION "r6_cli_docs_check: OK docs")

# Every cookbook recipe line through midigenesis_ws; without it (Qt-free core gate) "skip: ..." and the OK line.
if(TARGET midigenesis_ws)
    set(_mg738_ws $<TARGET_FILE:midigenesis_ws>)
else()
    set(_mg738_ws "none")
endif()
add_test(NAME docs.r6_cli_cookbook_runs COMMAND mg_core_tests r6_cli_docs_check cookbook "${_mg738_ws}" "${PROJECT_SOURCE_DIR}"
         "${CMAKE_CURRENT_BINARY_DIR}/r6_cli_cookbook" "${CMAKE_CURRENT_BINARY_DIR}/r6_cli_cookbook_transcript.txt")
set_tests_properties(docs.r6_cli_cookbook_runs PROPERTIES PASS_REGULAR_EXPRESSION "r6_cli_docs_check: OK cookbook" TIMEOUT 600
    ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
