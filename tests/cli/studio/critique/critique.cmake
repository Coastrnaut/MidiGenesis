# MG-731: critique commands. Included by tests/CMakeLists.txt, so CMAKE_CURRENT_SOURCE_DIR is tests/.
# Offline: the independent critic, and the in-process mock provider only for the role critic (labelled mock), 0 USD.
set(_mg731_dir "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/critique")

# Qt-free in-process checks (in-memory workspaces served per --project name).
mg_test_program(mg_core_tests r6_studio_critique_check "${_mg731_dir}/critique_check.cpp")
target_link_libraries(r6_studio_critique_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(r6_studio_critique_check)
add_test(NAME core.r6_studio_critique_run COMMAND mg_core_tests r6_studio_critique_check run "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_critique")
set_tests_properties(core.r6_studio_critique_run PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_critique_check: OK run")
# MG-4362 US2: whether the asked role answered, whether its answer is in the record, and why not.
add_test(NAME backlog.mg_4362.critique_spoke COMMAND mg_core_tests r6_studio_critique_check spoke "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_critique_spoke")
set_tests_properties(backlog.mg_4362.critique_spoke PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_critique_check: OK spoke" TIMEOUT 300)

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

# MG-1196: critique facts and critique s5a. In-process checks (Qt-free): the facts printer against the full-song
# runner's facts at commit 3190b5597 (tests/fixtures/orchestration/s5a/reference-3190b5597.tsv) on the dev fixture
# songs, and s5a through a stand-in for the host's loopback call (no socket, 0 USD, a stand-in reply is never a model
# result) with a scratch consent store; then the released midigenesis_ws host.
set(_mg1196_tsv "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/orchestration/s5a/reference-3190b5597.tsv")
mg_test_program(mg_core_tests studio_critique_s5a_check "${_mg731_dir}/critique_s5a_check.cpp")
target_link_libraries(studio_critique_s5a_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(studio_critique_s5a_check)
add_test(NAME core.studio_critique_facts COMMAND mg_core_tests studio_critique_s5a_check facts "${MG_FIXTURE_DIR}/mgl/genres" "${_mg1196_tsv}"
         "${CMAKE_CURRENT_BINARY_DIR}/studio_critique_facts")
set_tests_properties(core.studio_critique_facts PROPERTIES PASS_REGULAR_EXPRESSION "studio_critique_s5a_check: OK facts" TIMEOUT 300)
add_test(NAME core.studio_critique_s5a COMMAND mg_core_tests studio_critique_s5a_check s5a "${MG_FIXTURE_DIR}/mgl/genres"
         "${CMAKE_CURRENT_BINARY_DIR}/studio_critique_s5a")
set_tests_properties(core.studio_critique_s5a PROPERTIES PASS_REGULAR_EXPRESSION "studio_critique_s5a_check: OK s5a" TIMEOUT 300)
add_test(NAME cli.studio_critique_facts COMMAND mg_core_tests studio_critique_s5a_check cli "${_mg731_ws}" "${MG_FIXTURE_DIR}/mgl/genres"
         "${_mg1196_tsv}" "${CMAKE_CURRENT_BINARY_DIR}/studio_critique_facts_cli")
set_tests_properties(cli.studio_critique_facts PROPERTIES PASS_REGULAR_EXPRESSION "studio_critique_s5a_check: OK cli" TIMEOUT 600
    ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")

# MG-1196 T011 (owner decision, option A): the released midigenesis_ws host reaches local:qwen through the Qt support
# library. A loopback stand-in server on its own port (127.0.0.1 only; its reply is never a model result; 0 USD) and a
# scratch consent store: no consent -> zero connections; a non-loopback host -> refused before any connection; one
# request with the three files; a redirect refused and not followed. Qt builds only.
if(MIDIGENESIS_BUILD_QT AND TARGET mg_qtsupport AND TARGET midigenesis_ws)
    mg_test_program(mg_qt_tests studio_critique_s5a_ws_check "${_mg731_dir}/critique_s5a_ws_check.cpp")
    target_link_libraries(studio_critique_s5a_ws_check PRIVATE mg_core Qt6::Core Qt6::Network)
    mg_apply_flags(studio_critique_s5a_ws_check)
    add_test(NAME cli.studio_critique_s5a_loopback COMMAND mg_qt_tests studio_critique_s5a_ws_check "$<TARGET_FILE:midigenesis_ws>"
             "${MG_FIXTURE_DIR}/mgl/genres" "${CMAKE_CURRENT_BINARY_DIR}/studio_critique_s5a_loopback")
    set_tests_properties(cli.studio_critique_s5a_loopback PROPERTIES PASS_REGULAR_EXPRESSION "studio_critique_s5a_ws_check: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-1459 (AC-2): `critique run --provider local:qwen`. In-process (Qt-free): a stand-in for the host's loopback call (no
# socket; its reply is never a model result) with a scratch consent store. Then the released midigenesis_ws host against a
# planted loopback stand-in server on its own port and a closed port (no real LM Studio or provider is contacted; 0 USD).
add_test(NAME core.studio_critique_local_qwen COMMAND mg_core_tests r6_studio_critique_check local "${CMAKE_CURRENT_BINARY_DIR}/studio_critique_local_qwen")
set_tests_properties(core.studio_critique_local_qwen PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_critique_check: OK local" TIMEOUT 300)
if(MIDIGENESIS_BUILD_QT AND TARGET mg_qtsupport AND TARGET midigenesis_ws)
    mg_test_program(mg_qt_tests studio_critique_local_ws_check "${_mg731_dir}/critique_local_ws_check.cpp")
    target_link_libraries(studio_critique_local_ws_check PRIVATE mg_core Qt6::Core Qt6::Network)
    mg_apply_flags(studio_critique_local_ws_check)
    add_test(NAME cli.studio_critique.local_qwen COMMAND mg_qt_tests studio_critique_local_ws_check "$<TARGET_FILE:midigenesis_ws>"
             "${CMAKE_CURRENT_BINARY_DIR}/studio_critique_local_qwen_ws")
    set_tests_properties(cli.studio_critique.local_qwen PROPERTIES PASS_REGULAR_EXPRESSION "studio_critique_local_ws_check: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1329 (CAP-0043 AC-2): the same check under its acceptance name: without recorded consent the command exits 8 and
    # the stand-in sees no connection; with consent it sees one request.
    add_test(NAME backlog.cap_0043.ac02_apply_real_provider_studio_cli COMMAND mg_qt_tests studio_critique_local_ws_check
             "$<TARGET_FILE:midigenesis_ws>" "${CMAKE_CURRENT_BINARY_DIR}/cap_0043_ac02")
    set_tests_properties(backlog.cap_0043.ac02_apply_real_provider_studio_cli PROPERTIES PASS_REGULAR_EXPRESSION "studio_critique_local_ws_check: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1331 (CAP-0045 AC-2): addresses that only look like this computer are refused before any connection.
    add_test(NAME backlog.cap_0045.ac02_local_plan_call_loopback_bypass COMMAND mg_qt_tests studio_critique_local_ws_check
             "$<TARGET_FILE:midigenesis_ws>" "${CMAKE_CURRENT_BINARY_DIR}/cap_0045_ac02" bypass)
    set_tests_properties(backlog.cap_0045.ac02_local_plan_call_loopback_bypass PROPERTIES PASS_REGULAR_EXPRESSION "studio_critique_local_ws_check: OK bypass" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-4291: the critique check compares a sentence with the finding at its place. In-process and offline; the scripted model is
# a stand-in, never a real model.
mg_test_program(mg_core_tests critique_right_finding_check "${CMAKE_CURRENT_SOURCE_DIR}/r6/critique/check/right_finding_check.cpp")
target_link_libraries(critique_right_finding_check PRIVATE mg_studio_cli mg_mcp mg_core)
mg_apply_flags(critique_right_finding_check)
add_test(NAME core.critique_right_finding COMMAND mg_core_tests critique_right_finding_check core)
add_test(NAME mcp.critique_right_finding COMMAND mg_core_tests critique_right_finding_check mcp)
add_test(NAME core.studio_critique_right_finding COMMAND mg_core_tests critique_right_finding_check studio
         "${CMAKE_CURRENT_BINARY_DIR}/studio_critique_right_finding")
set_tests_properties(core.critique_right_finding mcp.critique_right_finding core.studio_critique_right_finding PROPERTIES
    PASS_REGULAR_EXPRESSION "critique_right_finding_check [a-z]+: OK" TIMEOUT 300)
