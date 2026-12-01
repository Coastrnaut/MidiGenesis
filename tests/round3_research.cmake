# Round 3 research review gate (MG-316). Included from tests/CMakeLists.txt inside the Python3_FOUND guard.
# Offline, text-only (no Qt), so it runs in every preset including core-only.

# MG-316: >=40 verified Round 3 sources (distinct URLs), >=5 primary co-creation studies, all section-3 plan sources,
# every decision of plan sections 3-6 mapped to sources, hypothesis and owners; negative self-test.
add_test(NAME research.review_gate COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/research_review_check.py")
set_tests_properties(research.review_gate PROPERTIES PASS_REGULAR_EXPRESSION "research review: [0-9]+ verified Round 3 sources .*13/13 plan sources, [0-9]+ decisions mapped, [0-9]+ review findings, 0 defects")
add_test(NAME research.review_gate_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_research_review_check.py")
set_tests_properties(research.review_gate_negative PROPERTIES PASS_REGULAR_EXPRESSION "research review negative: [0-9]+/[0-9]+ mutations rejected, 0 failures")
