# Batch plan item 277 (MG-853): documentation checks in C++ (docs check, MGL grammar reference, release docs, online-offer
# docs); parity record tests/repo_check/parity/r6-277.json (full lines in .autonomy/evidence/MG-853/parity.md).
#
# The docs check and the grammar check run the built product tools. mg_repo_check starts no process, so these tests run
# the job driver tests/repo_check/drivers/r6-277-jobs.cmake: it runs the program runs the check asks for with
# execute_process and calls the check again until it gives its verdict (protocol in tools/repo_check/checks/doc_jobs.h).
function(_mg_r6_277_jobs_test)
    cmake_parse_arguments(JT "" "NAME;CHECK;TIMEOUT;PASS_REGULAR_EXPRESSION" "ARGS" ${ARGN})
    set(arg_defs "")
    set(i 0)
    foreach(arg IN LISTS JT_ARGS)
        list(APPEND arg_defs "-DMG_RC_ARG${i}=${arg}")
        math(EXPR i "${i} + 1")
    endforeach()
    add_test(NAME ${JT_NAME}
        COMMAND ${CMAKE_COMMAND}
            "-DMG_RC_EXE=$<TARGET_FILE:mg_repo_check>"
            "-DMG_RC_CHECK=${JT_CHECK}"
            "-DMG_RC_ROOT=${PROJECT_SOURCE_DIR}"
            "-DMG_RC_WORK=${CMAKE_BINARY_DIR}/repo_check/${JT_NAME}"
            "-DMG_RC_ARGC=${i}"
            ${arg_defs}
            -P "${CMAKE_CURRENT_SOURCE_DIR}/repo_check/drivers/r6-277-jobs.cmake")
    set_tests_properties(${JT_NAME} PROPERTIES TIMEOUT ${JT_TIMEOUT} PASS_REGULAR_EXPRESSION "${JT_PASS_REGULAR_EXPRESSION}")
    set_property(GLOBAL APPEND PROPERTY MG_REPO_CHECK_REGISTRATIONS "${JT_NAME}\t${JT_CHECK}")
endfunction()

# MG-300: documentation checker driven by the built tools (verified examples, count markers, generated MGL pages,
# removed-model rule, internal links, sample compositions) and its negative self-test (was scripts/docs_check.py and
# tests/scripts/test_docs_check.py). midigenesis_ws needs Qt (mg_workspace_qt): the Qt-free core preset has no such
# target and reports its examples as not supplied, as before.
set(_mg_docs_ws_args)
if(TARGET midigenesis_ws)
    set(_mg_docs_ws_args --ws $<TARGET_FILE:midigenesis_ws>)
endif()
# MG-1856: the host the documented commands run on (run examples name theirs with host=windows,linux,macos).
if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    set(_mg_docs_host windows)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    set(_mg_docs_host macos)
else()
    set(_mg_docs_host linux)
endif()
_mg_r6_277_jobs_test(NAME docs.check CHECK docs-check TIMEOUT 900
    ARGS --midigenesis $<TARGET_FILE:midigenesis> --mcp $<TARGET_FILE:midigenesis_mcp> --metric-tool $<TARGET_FILE:mg_core_tests>
         --program metric_tool ${_mg_docs_ws_args} --host ${_mg_docs_host}
    PASS_REGULAR_EXPRESSION "docs check: [0-9]+ blocks/[0-9]+ commands verified, .*[^0-9] 0 defects")
# MG-572: midigenesis_ws (mg_workspace_qt) needs the Qt runtime and its SQL driver plugin, as workspace.ws_cli_process.
set_tests_properties(docs.check PROPERTIES ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
# MG-1856 (AC-2): every product-tool command of README.md and the quickstart, engines, ai-composer and professional guides
# is a run example tagged with its hosts (or a usage synopsis) and runs offline on this host with its documented exit code.
_mg_r6_277_jobs_test(NAME docs.documented_commands_run CHECK docs-check TIMEOUT 900
    ARGS --midigenesis $<TARGET_FILE:midigenesis> --mcp $<TARGET_FILE:midigenesis_mcp> ${_mg_docs_ws_args}
         --host ${_mg_docs_host} --scope commands --only hosts,examples
    PASS_REGULAR_EXPRESSION "documented commands: [1-9][0-9]* blocks/[0-9]+ commands run on [a-z]+, [0-9]+ blocks for other hosts; 0 defects")
set_tests_properties(docs.documented_commands_run PROPERTIES ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
# MG-3784: the build guide's cmake, ctest and cpack commands name existing presets (of the right kind), targets, scripts
# and options, and every such block carries a host tag. Read only; the commands are never run.
mg_add_repo_check(NAME docs.build_guide_commands_exist CHECK build-guide-commands
    PASS_REGULAR_EXPRESSION "build guide commands: [1-9][0-9]* blocks, [0-9]+ commands, [0-9]+ names checked. 0 defects")
_mg_r6_277_jobs_test(NAME docs.check_negative CHECK docs-check TIMEOUT 900
    ARGS --midigenesis $<TARGET_FILE:midigenesis> --self-test
    PASS_REGULAR_EXPRESSION "docs check selftest: all [0-9]+ defects detected")

# MG-149 follow-up: docs/mgl/grammar.md names every lexer keyword (src/mgl/lexer.cpp) and every mgl example in it
# validates with the built CLI; negative self-test injects one defect per rule (was scripts/check_mgl_grammar_doc.py).
_mg_r6_277_jobs_test(NAME docs.mgl_grammar_complete CHECK mgl-grammar-doc TIMEOUT 300
    ARGS --midigenesis $<TARGET_FILE:midigenesis>
    PASS_REGULAR_EXPRESSION "mgl grammar doc: OK keywords=[0-9]+ examples=[0-9]+ validated=[1-9]")
_mg_r6_277_jobs_test(NAME docs.mgl_grammar_complete_negative CHECK mgl-grammar-doc TIMEOUT 300
    ARGS --midigenesis $<TARGET_FILE:midigenesis> --self-test
    PASS_REGULAR_EXPRESSION "mgl grammar doc selftest: all [0-9]+ defects detected")

# MG-579: release and packaging documentation (Qt modules equal the build, owner decisions, owner-only checks
# separated, README accuracy, no publication claim; was scripts/release_docs_check.py).
mg_add_repo_check(NAME governance.release_docs CHECK release-docs PASS_REGULAR_EXPRESSION "release docs: OK")
mg_add_repo_check(NAME governance.release_docs_negative CHECK release-docs ARGS --self-test
    PASS_REGULAR_EXPRESSION "release docs selftest: all [0-9]+ defects detected")

# MG-585: the constitution and the privacy, provider and composer guides state the online-offer default (was
# scripts/online_offer_docs_check.py).
mg_add_repo_check(NAME docs.online_offer_policy CHECK online-offer-docs PASS_REGULAR_EXPRESSION "online offer docs: OK")
set_tests_properties(docs.online_offer_policy PROPERTIES TIMEOUT 60)
