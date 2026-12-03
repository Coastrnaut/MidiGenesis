# Round 5 research note checks (MG-613 onward). Included from tests/CMakeLists.txt inside the Python3_FOUND guard.
# Offline, text-only (no Qt), so they run in every preset; the docs.* prefix keeps them in the Release suite only.

# MG-613: song craft research register: every Round 5 feature MG-612..MG-643 traced to a registered source or a lab
# path with limits, new sources S1100..S1149 cited and consistent with the register, lab index, no fabricated
# listening or user research; negative self-test mutates the real note and register.
add_test(NAME docs.round5_research_mg613 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round5_research_check.py")
set_tests_properties(docs.round5_research_mg613 PROPERTIES TIMEOUT 120
    PASS_REGULAR_EXPRESSION "round5 research MG-613: 32/32 features, [0-9]+ rows, [0-9]+ new sources cited, [0-9]+ sources cited, [0-9]+ lab documents, 0 defects")
add_test(NAME docs.round5_research_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round5_research_check.py" --self-test)
set_tests_properties(docs.round5_research_negative PROPERTIES TIMEOUT 120
    PASS_REGULAR_EXPRESSION "round5 research negative: ([0-9]+)/[0-9]+ mutations rejected, 0 failures")
