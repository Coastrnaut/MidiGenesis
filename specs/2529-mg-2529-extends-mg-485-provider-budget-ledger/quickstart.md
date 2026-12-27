# Quickstart: MG-2529

Prerequisite: an agent Release build (`agent-ninja-release`) of mg_core_tests and the studio CLI.

1. `ctest --preset agent-ninja-release -R "^backlog\.r8_256\.ac0[1-3]$"` → three passes: racing reservers respect
   retained context, cost policy and breaker; eligibility leaves the ledger byte-identical; 64 racers all answered
   within 5 s; the uncertainty view groups every planted attempt once.
2. `ctest --preset agent-ninja-release -R "^cli\.r8_256_budget_uncertainty$"` → the CLI view and `budget check --calls`
   output match the contract (contracts/budget-guards.md).
3. Regression: `ctest -R "^(core\.provider_budget_(standalone|concurrency|crash)|test_provider_budget_sqlite)$"` pass
   unchanged.
4. Governance: `ctest -R "^governance\.(interface_index|r6_test_honesty)$"` (new CLI command in the interface index).
No step contacts a provider; all attempts are planted or mock.
