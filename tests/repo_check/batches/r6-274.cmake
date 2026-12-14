# Batch plan item 274 (MG-850): Studio 2.0-5 research note checks and the Studio 2.0/4 user guide checks; parity record
# tests/repo_check/parity/r6-274.json. The source register reader is tools/repo_check/helpers/source_register.h
# (the Python source register reader was removed by MG-869).
# MG-304..MG-308: Studio 2.0 human-factors research notes (structure, sources, traceability, no observed-user claims)
# (was scripts/round3_research_check.py); the negative test is the former tests/scripts/test_round3_research_check.py.
# The literal "(" is written [(]: a backslash escape does not survive the mg_add_repo_check argument list.
# A literal "(" is written [(]: a backslash escape does not survive the mg_add_repo_check argument list.
mg_add_repo_check(NAME research.round3_mg304 CHECK round3-research ARGS --feature MG-304
    PASS_REGULAR_EXPRESSION "round3 research MG-304: OK [(]18/18 guidelines traced")
mg_add_repo_check(NAME research.round3_mg305 CHECK round3-research ARGS --feature MG-305
    PASS_REGULAR_EXPRESSION "round3 research MG-305: OK [(][0-9]+ findings, 18/18 heuristics assessed")
mg_add_repo_check(NAME research.round3_mg306 CHECK round3-research ARGS --feature MG-306
    PASS_REGULAR_EXPRESSION "round3 research MG-306: OK [(][0-9]+ conventions, [4-5] verified DAWs")
mg_add_repo_check(NAME research.round3_mg307 CHECK round3-research ARGS --feature MG-307
    PASS_REGULAR_EXPRESSION "round3 research MG-307: OK [(]([5-9]|[1-9][0-9]+) primary studies")
mg_add_repo_check(NAME research.round3_mg308 CHECK round3-research ARGS --feature MG-308
    PASS_REGULAR_EXPRESSION "round3 research MG-308: OK [(][0-9]+ checklist items, 17/17 required criteria")
mg_add_repo_check(NAME research.round3_negative CHECK round3-research ARGS --self-test
    PASS_REGULAR_EXPRESSION "round3 research selftest: all [0-9]+ defects detected")
# MG-583: AI-first onboarding research (structure, decision table, registered sources S990..S1009, topic and
# owner-decision coverage, limits, no fabricated user research) (was scripts/round4_research_check.py and
# tests/round4_research.cmake); the negative test is the former tests/scripts/test_round4_research_check.py.
mg_add_repo_check(NAME docs.round4_research_mg583 CHECK round4-research ARGS --feature MG-583
    PASS_REGULAR_EXPRESSION "round4 research MG-583: [0-9]+ decisions, [0-9]+ new sources cited, [0-9]+ sources cited, 7/7 topics, 5/5 owner decisions, 0 defects")
mg_add_repo_check(NAME docs.round4_research_negative CHECK round4-research ARGS --self-test
    PASS_REGULAR_EXPRESSION "round4 research negative: [0-9]+/[0-9]+ mutations rejected, 0 failures")
# MG-613: song craft research register (every the album plan feature traced, new sources S1100..S1149 consistent with the
# register, lab index, no fabricated listening or user research) (was scripts/round5_research_check.py and
# tests/round5_research.cmake); the negative test mutates the real note and register in memory.
mg_add_repo_check(NAME docs.round5_research_mg613 CHECK round5-research
    PASS_REGULAR_EXPRESSION "round5 research MG-613: 32/32 features, [0-9]+ rows, [0-9]+ new sources cited, [0-9]+ sources cited, [0-9]+ lab documents, 0 defects")
mg_add_repo_check(NAME docs.round5_research_negative CHECK round5-research ARGS --self-test
    PASS_REGULAR_EXPRESSION "round5 research negative: ([0-9]+)/[0-9]+ mutations rejected, 0 failures")
set_tests_properties(docs.round5_research_mg613 docs.round5_research_negative PROPERTIES TIMEOUT 120)
# MG-572..MG-574 Studio 2.0 user guides and MG-604 AI-first quickstart: schema tables and migration numbers, menu paths
# and keys, cited tests (registered names from ctest itself, listed by r6-274/guides_driver.cmake), workflow
# traceability, native screenshots, links, flow steps and obsolete paths (was scripts/round3_guides_check.py); the
# negative test is the former tests/scripts/test_round3_guides_check.py.
foreach(_mg850_guide 572 573 574 604)
    if(_mg850_guide STREQUAL "604")
        set(_mg850_name docs.round4_guide_mg604)
    else()
        set(_mg850_name docs.round3_guide_mg${_mg850_guide})
    endif()
    add_test(NAME ${_mg850_name}
        COMMAND ${CMAKE_COMMAND}
            "-DEXE=$<TARGET_FILE:mg_repo_check>"
            "-DCTEST=${CMAKE_CTEST_COMMAND}"
            "-DBUILD_DIR=${CMAKE_BINARY_DIR}"
            "-DCONFIG=$<CONFIG>"
            "-DROOT=${PROJECT_SOURCE_DIR}"
            -DFEATURE=MG-${_mg850_guide}
            "-DOUT=${CMAKE_BINARY_DIR}/repo_check/r6-274/ctest-mg${_mg850_guide}.json"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/repo_check/r6-274/guides_driver.cmake")
    set_tests_properties(${_mg850_name} PROPERTIES TIMEOUT 300
        PASS_REGULAR_EXPRESSION "round3 guide MG-${_mg850_guide}: OK")
    set_property(GLOBAL APPEND PROPERTY MG_REPO_CHECK_REGISTRATIONS "${_mg850_name}\tround3-guides")
endforeach()
mg_add_repo_check(NAME docs.round3_guides_negative CHECK round3-guides ARGS --self-test
    PASS_REGULAR_EXPRESSION "round3 guides selftest: all [0-9]+ defects detected")
