# Batch plan item 278 (MG-854): research register, source register, research review and experimental protocol checks;
# parity record tests/repo_check/parity/r6-278.json. The register reader is tools/repo_check/helpers/source_register.h
# (the Python source register reader was removed by MG-869).
# A literal "(" is written [(]: a backslash escape does not survive the mg_add_repo_check argument list.
# MG-140: research source register coverage of every active feature and its Markdown view (was
# scripts/research_check.py); the test runs the committed register plus the planted cases of the former
# tests/scripts/test_research_check.py.
mg_add_repo_check(NAME governance.research_register CHECK research-register ARGS --self-test
    PASS_REGULAR_EXPRESSION "research register selftest: [0-9]+/[0-9]+ cases passed")
# RP-174: doubled, misplaced and damaged records of the source register (one record per line since MG-1113 amendment 001)
# and union-merge damage of its Markdown view. The register is LF-only; the Markdown view merges by union.
mg_add_repo_check(NAME governance.source_register_duplicates CHECK source-register
    PASS_REGULAR_EXPRESSION "source register: 0 errors, [0-9]+ warnings")
set_tests_properties(governance.source_register_duplicates PROPERTIES LABELS governance)
# The former tests/scripts/test_source_register_check.py: the validator self-test, then union-merge damage and two
# branches that add the same record, in temporary git repositories (local git only) by tests/repo_check/r6-278/merge_driver.cmake.
add_test(NAME governance.source_register_negative
    COMMAND ${CMAKE_COMMAND}
        "-DEXE=$<TARGET_FILE:mg_repo_check>"
        "-DROOT=${PROJECT_SOURCE_DIR}"
        "-DWORK=${CMAKE_BINARY_DIR}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/repo_check/r6-278/merge_driver.cmake")
set_tests_properties(governance.source_register_negative PROPERTIES LABELS governance TIMEOUT 300
    PASS_REGULAR_EXPRESSION "source register merge cases: OK")
set_property(GLOBAL APPEND PROPERTY MG_REPO_CHECK_REGISTRATIONS "governance.source_register_negative\tsource-register")
# MG-316: Round 3 research review gate (was scripts/research_review_check.py and tests/round3_research.cmake); the
# negative test is the former tests/scripts/test_research_review_check.py.
mg_add_repo_check(NAME research.review_gate CHECK research-review
    PASS_REGULAR_EXPRESSION "research review: [0-9]+ verified Round 3 sources .*13/13 plan sources, [0-9]+ decisions mapped, [0-9]+ review findings, 0 defects")
mg_add_repo_check(NAME research.review_gate_negative CHECK research-review ARGS --self-test
    PASS_REGULAR_EXPRESSION "research review negative: [0-9]+/[0-9]+ mutations rejected, 0 failures")
# MG-145: frozen preregistration, sealed holdout, reproducibility manifest and pending human evidence (was
# scripts/protocol_check.py); the negative test is the former tests/scripts/test_protocol_check.py.
mg_add_repo_check(NAME governance.protocol CHECK protocol ARGS check
    PASS_REGULAR_EXPRESSION "protocol clean")
mg_add_repo_check(NAME governance.protocol_negative CHECK protocol ARGS --self-test
    PASS_REGULAR_EXPRESSION "protocol selftest: [0-9]+/[0-9]+ cases passed")
