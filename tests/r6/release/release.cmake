# MG-826 (R6-090): Paper v2 evidence pack assembly (`release assemble|check`) on a planted pipeline root (E81, E82 run on
# the slot binaries as the planted evidence build; E86 a not_run cost-class entry); offline, never of record. Included
# by tests/r6/experiments.cmake (inside the Python3_FOUND block; CMAKE_CURRENT_SOURCE_DIR is tests/). Tests:
# governance.r6_release_complete, governance.r6_release_verify, governance.r6_release_reuse.
# MG-971: converted from test_release.py; `mg_evidence release` (and its setup commands) run as subprocesses on a
# planted root from tests/r6/hb. The fixture analyses stay Python files run by the pipeline's runner.
if(TARGET mg_evidence)
mg_r7_converted_test(
    NAME "governance.r6_release_(complete|verify|reuse)"
    PROGRAM r6_release RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/release.cpp"
    SUBJECT_HEADERS tools/evidence/run.h tools/evidence/claims.h
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES tests/r6/hb/hb_evidence.h tests/r6/hb/hb_pipeline_root.h
    ALLOW_LINKS hb_test_support
    FIXTURES tests/r6/pipeline/orchestrator/fixtures
    OLD_HARNESS tests/r6/release/test_release.py)
foreach(_mg826 IN ITEMS complete verify reuse)
    add_test(NAME governance.r6_release_${_mg826} COMMAND mg_core_tests r6_release ${_mg826} ${_mg_hb_args})
    set_tests_properties(governance.r6_release_${_mg826} PROPERTIES LABELS governance
                         PASS_REGULAR_EXPRESSION "r6_release_${_mg826}: OK" TIMEOUT 900)
endforeach()
endif()
