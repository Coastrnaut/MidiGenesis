# Round 4 research note checks (MG-583 onward). Included from tests/CMakeLists.txt inside the Python3_FOUND guard.
# Offline, text-only (no Qt), so they run in every preset; the docs.* prefix keeps them in the Release suite only.

# MG-583: AI-first onboarding research: structure, decision table, registered sources S990..S1009, topic and
# owner-decision coverage, limits, no fabricated user research; negative self-test.
add_test(NAME docs.round4_research_mg583 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round4_research_check.py" --feature MG-583)
set_tests_properties(docs.round4_research_mg583 PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "round4 research MG-583: [0-9]+ decisions, [0-9]+ new sources cited, [0-9]+ sources cited, 7/7 topics, 5/5 owner decisions, 0 defects")
add_test(NAME docs.round4_research_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_round4_research_check.py")
set_tests_properties(docs.round4_research_negative PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "round4 research negative: [0-9]+/[0-9]+ mutations rejected, 0 failures")
