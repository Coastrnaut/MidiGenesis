# Quickstart: MG-5130

Build mg_core_tests, then:
`ctest --preset agent-ninja-release -R "^(core\.pairwise_judge|backlog\.cap_0099\.ac01_show_judge_order_disagreement_tie)$"`

Expected: 2 tests, all passed.
