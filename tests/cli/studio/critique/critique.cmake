# MG-731 (R6-209): critique commands. Included by tests/CMakeLists.txt, so CMAKE_CURRENT_SOURCE_DIR is tests/.
# Offline: the independent critic, and the in-process mock provider only for the role critic (labelled mock), 0 USD.
set(_mg731_dir "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/critique")

# Qt-free in-process checks (in-memory workspaces served per --project name).
mg_test_program(mg_core_tests r6_studio_critique_check "${_mg731_dir}/critique_check.cpp")
target_link_libraries(r6_studio_critique_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(r6_studio_critique_check)
add_test(NAME core.r6_studio_critique_run COMMAND mg_core_tests r6_studio_critique_check run "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_critique")
set_tests_properties(core.r6_studio_critique_run PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_critique_check: OK run")

# Through midigenesis_ws on a temporary project directory; without midigenesis_ws (Qt-free core gate) the mode prints
# "skip: ..." and its OK line.
if(TARGET midigenesis_ws)
    set(_mg731_ws $<TARGET_FILE:midigenesis_ws>)
else()
    set(_mg731_ws "none")
endif()
add_test(NAME cli.r6_studio_critique COMMAND mg_core_tests r6_studio_critique_check cli "${_mg731_ws}"
         "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_critique_cli" "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_critique_transcript.txt")
set_tests_properties(cli.r6_studio_critique PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_critique_check: OK cli" TIMEOUT 600
    ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
