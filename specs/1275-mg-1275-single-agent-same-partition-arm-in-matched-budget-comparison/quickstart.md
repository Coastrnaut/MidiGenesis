# Quickstart (MG-1275)

Build `mg_core_tests`; run `ctest -R "^core\.matched_budget_arms$"`. Expected: `matched_budget_arms_check: OK`.

## Results 2026-12-21 (slot 5, Windows, Release, agent-ninja-release)

- Passed: core.matched_budget_arms (5-role partition, five planted mismatches refused with their codes, bad input refused). No provider exists in the check.
