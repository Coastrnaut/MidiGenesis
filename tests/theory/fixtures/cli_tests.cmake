# Round 7 group G5a (MG-924..MG-926): CLI tests of `studio theory fixtures ...`, included from tests/cli/CMakeLists.txt.
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    add_test(NAME cli.r7_theory_fixtures_generate
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DFIXTURES=${PROJECT_SOURCE_DIR}/tests/r6/theory/fixtures"
                "-DDEFINITIONS=${PROJECT_SOURCE_DIR}/docs/lab/engineering/rounds/round6/contracts/theory-definitions.md"
                "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_theory_fixtures_generate"
                -P "${PROJECT_SOURCE_DIR}/tests/r7/theory_fixtures/theory_fixtures_cli.cmake")
    set_tests_properties(cli.r7_theory_fixtures_generate PROPERTIES PASS_REGULAR_EXPRESSION "r7_theory_fixtures_generate: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-926: cli.r7_theory_fixtures (check, check-definitions, write-manifest through both hosts; planted copy).
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    add_test(NAME cli.r7_theory_fixtures
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DREPO=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_theory_fixtures"
                -P "${PROJECT_SOURCE_DIR}/tests/r7/theory_fixtures/theory_fixtures_check_cli.cmake")
    set_tests_properties(cli.r7_theory_fixtures PROPERTIES PASS_REGULAR_EXPRESSION "r7_theory_fixtures: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
