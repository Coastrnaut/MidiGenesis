# Quickstart: MG-2520 part 1

Build `mg_core_tests`, then `ctest --preset agent-ninja-release -R "^(backlog\.r8_247\.ac0[12]|.*cost_token_view.*)$"`.
Expected: `mg2520_cost_attribution_check: OK` twice.
