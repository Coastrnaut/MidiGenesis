# Round 7 group G5b "Validity sets" (MG-927..929). Included by tests/CMakeLists.txt, so CMAKE_CURRENT_SOURCE_DIR is
# tests/. Inputs are the committed development fixtures (class D) and planted copies (class P) only; never registered
# evaluation inputs or out/r6-holdout. Offline, 0 USD.
set(_g5b_dir "${CMAKE_CURRENT_SOURCE_DIR}/r7/validity_sets")

# MG-927: the MG-701 critique set port (Qt-free core checks).
mg_test_program(mg_core_tests r7_critique_set_check "${_g5b_dir}/critique_set_check.cpp")
target_link_libraries(r7_critique_set_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(r7_critique_set_check)
add_test(NAME core.r7_critique_set COMMAND mg_core_tests r7_critique_set_check write "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r7_critique_set PROPERTIES PASS_REGULAR_EXPRESSION "r7_critique_set_check: OK write" TIMEOUT 300)
add_test(NAME core.r7_critique_set_check COMMAND mg_core_tests r7_critique_set_check check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r7_critique_set_check PROPERTIES PASS_REGULAR_EXPRESSION "r7_critique_set_check: OK check" TIMEOUT 300)

# The commands through midigenesis_ws (cmake -P). Script names stay literal: governance.cmake_script_policy reads a
# ${...} in a -P path as a wildcard (a "${_t}_cli.cmake" loop would claim every *_cli.cmake in the repo).
if(TARGET midigenesis_ws)
    add_test(NAME cli.r7_critique_set
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_critique_set_cli" -P "${_g5b_dir}/critique_set_cli.cmake")
    set_tests_properties(cli.r7_critique_set PROPERTIES PASS_REGULAR_EXPRESSION "cli.r7_critique_set: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()

# The validity-set generators include and call nothing of the checkers they are judged against (list-driven; G5a adds a
# generator with one line in tests/governance/r7_generator_independence.cmake).
add_test(NAME governance.r7_generator_independence
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_generator_independence"
                 -P "${PROJECT_SOURCE_DIR}/tests/governance/r7_generator_independence.cmake")
set_tests_properties(governance.r7_generator_independence PROPERTIES TIMEOUT 120 LABELS governance
                     PASS_REGULAR_EXPRESSION "r7_generator_independence: OK")

# MG-928: paraphrase audit, plan fields and theory key --batch (Qt-free core checks; Python goldens in fixtures/mg928).
mg_test_program(mg_core_tests r7_mg928_check "${_g5b_dir}/paraphrase_plan_key_check.cpp")
target_link_libraries(r7_mg928_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(r7_mg928_check)
add_test(NAME core.r7_paraphrase_audit COMMAND mg_core_tests r7_mg928_check paraphrase "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r7_paraphrase_audit PROPERTIES PASS_REGULAR_EXPRESSION "r7_mg928_check: OK paraphrase" TIMEOUT 300)
add_test(NAME core.r7_plan_fields COMMAND mg_core_tests r7_mg928_check plan "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r7_plan_fields PROPERTIES PASS_REGULAR_EXPRESSION "r7_mg928_check: OK plan" TIMEOUT 300)
add_test(NAME core.r7_key_batch COMMAND mg_core_tests r7_mg928_check keybatch "${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/r7_key_batch")
set_tests_properties(core.r7_key_batch PROPERTIES PASS_REGULAR_EXPRESSION "r7_mg928_check: OK keybatch" TIMEOUT 600)
if(TARGET midigenesis_ws)
    add_test(NAME cli.r7_paraphrase_audit
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_paraphrase_audit_cli" -P "${_g5b_dir}/paraphrase_audit_cli.cmake")
    set_tests_properties(cli.r7_paraphrase_audit PROPERTIES PASS_REGULAR_EXPRESSION "cli.r7_paraphrase_audit: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    add_test(NAME cli.r7_key_batch
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_key_batch_cli" -P "${_g5b_dir}/key_batch_cli.cmake")
    set_tests_properties(cli.r7_key_batch PROPERTIES PASS_REGULAR_EXPRESSION "cli.r7_key_batch: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()

# MG-929: lab check-set and validity levels --summary rho (Qt-free core checks; Python goldens in fixtures/mg929).
mg_test_program(mg_core_tests r7_mg929_check "${_g5b_dir}/check_set_check.cpp")
target_link_libraries(r7_mg929_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(r7_mg929_check)
add_test(NAME core.r7_check_set COMMAND mg_core_tests r7_mg929_check check-set "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r7_check_set PROPERTIES PASS_REGULAR_EXPRESSION "r7_mg929_check: OK check-set" TIMEOUT 900)
add_test(NAME core.r7_check_set_level_mismatch COMMAND mg_core_tests r7_mg929_check level-mismatch "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r7_check_set_level_mismatch PROPERTIES PASS_REGULAR_EXPRESSION "r7_mg929_check: OK level-mismatch" TIMEOUT 300)
add_test(NAME core.r7_levels_summary COMMAND mg_core_tests r7_mg929_check summary "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r7_levels_summary PROPERTIES PASS_REGULAR_EXPRESSION "r7_mg929_check: OK summary" TIMEOUT 600)
if(TARGET midigenesis_ws)
    add_test(NAME cli.r7_check_set
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_check_set_cli" -P "${_g5b_dir}/check_set_cli.cmake")
    set_tests_properties(cli.r7_check_set PROPERTIES PASS_REGULAR_EXPRESSION "cli.r7_check_set: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    add_test(NAME cli.r7_levels_summary
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_levels_summary_cli" -P "${_g5b_dir}/levels_summary_cli.cmake")
    set_tests_properties(cli.r7_levels_summary PROPERTIES PASS_REGULAR_EXPRESSION "cli.r7_levels_summary: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()
