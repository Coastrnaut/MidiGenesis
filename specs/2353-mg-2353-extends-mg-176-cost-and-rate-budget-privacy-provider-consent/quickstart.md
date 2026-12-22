# Quickstart: MG-2353 part 1

Build `mg_core_tests` through the build token, then:

    ctest --preset agent-ninja-release -R "^(backlog\.r8_080\.ac01|unit\.budget|test_budget)$"

Expected: `mg2353_max_tokens_cap_check: OK` (3 caps refuse with 0 sends, positive limit and no-cap admitted, planted
MG-176 admission refused).
