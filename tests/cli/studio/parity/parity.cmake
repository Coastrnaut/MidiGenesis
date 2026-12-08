# MG-732 (R6-071): CLI-GUI service-seam parity map, golden tests and repeat identity. Included by tests/CMakeLists.txt,
# so CMAKE_CURRENT_SOURCE_DIR is tests/. Qt-free program; offline (no provider, no network). Verification checks by
# construction, never claim support.
set(_mg732_dir "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/parity")
mg_test_program(mg_core_tests r6_cli_parity_check "${_mg732_dir}/parity_check.cpp")
target_link_libraries(r6_cli_parity_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(r6_cli_parity_check)

# The map: completeness, fields, exemption classes, static scan of every named file, report freshness.
add_test(NAME governance.r6_cli_parity COMMAND mg_core_tests r6_cli_parity_check map "${PROJECT_SOURCE_DIR}")
set_tests_properties(governance.r6_cli_parity PROPERTIES PASS_REGULAR_EXPRESSION "r6_cli_parity_check: OK map")
set_property(TEST governance.r6_cli_parity APPEND PROPERTY LABELS generated-staleness)  # cmake/regen_generated.cmake
# Planted maps (a missing call, an unmapped command, a stale command, an unknown exemption class, a divergent entry
# without its reason): each must fail the map check.
add_test(NAME governance.r6_cli_parity_planted COMMAND mg_core_tests r6_cli_parity_check planted "${PROJECT_SOURCE_DIR}"
         "${CMAKE_CURRENT_BINARY_DIR}/r6_cli_parity_planted")
set_tests_properties(governance.r6_cli_parity_planted PROPERTIES PASS_REGULAR_EXPRESSION "r6_cli_parity_check: OK planted")

# Golden: the CLI route and the GUI's seam calls on equal in-memory fixtures.
add_test(NAME cli.r6_parity_golden COMMAND mg_core_tests r6_cli_parity_check golden "${PROJECT_SOURCE_DIR}"
         "${CMAKE_CURRENT_BINARY_DIR}/r6_parity_golden" "${CMAKE_CURRENT_BINARY_DIR}/r6_parity_golden_transcript.txt")
set_tests_properties(cli.r6_parity_golden PROPERTIES PASS_REGULAR_EXPRESSION "r6_cli_parity_check: OK golden" TIMEOUT 600)

# Through midigenesis_ws (fresh processes); without it (Qt-free core gate) the modes print "skip: ..." and their OK line.
if(TARGET midigenesis_ws)
    set(_mg732_ws $<TARGET_FILE:midigenesis_ws>)
else()
    set(_mg732_ws "none")
endif()
add_test(NAME cli.r6_parity_execute COMMAND mg_core_tests r6_cli_parity_check execute "${_mg732_ws}" "${PROJECT_SOURCE_DIR}"
         "${CMAKE_CURRENT_BINARY_DIR}/r6_parity_execute")
set_tests_properties(cli.r6_parity_execute PROPERTIES PASS_REGULAR_EXPRESSION "r6_cli_parity_check: OK execute" TIMEOUT 600
    ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
add_test(NAME cli.r6_studio_repeat_identity COMMAND mg_core_tests r6_cli_parity_check repeat "${_mg732_ws}" "${PROJECT_SOURCE_DIR}"
         "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_repeat_identity" "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_repeat_identity_transcript.txt")
set_tests_properties(cli.r6_studio_repeat_identity PROPERTIES PASS_REGULAR_EXPRESSION "r6_cli_parity_check: OK repeat" TIMEOUT 900
    ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
