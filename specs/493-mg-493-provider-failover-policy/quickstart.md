# Quickstart: MG-493 validation

1. `ctest --preset windows-msvc-release -R core.failover_policy_standalone` - decision table for every failure kind;
   pause log: pending, user-only resolution, single resolution, profile/consent rules, wait-and-retry reserves a new
   attempt and is refused when the budget is exhausted.
2. `ctest --preset windows-msvc-release -R test_provider_factory` - 429, 529 and spend-limit answers through the full
   chain reach the mock adapter once, no key-file account switch, pause stored; 401 with key-file accounts still
   switches (existing behaviour).
3. `ctest --preset windows-msvc-release -R test_provider_budget_sqlite` - a pending pause survives reopen.
4. Core-only: `ctest --preset windows-msvc-core-debug -R failover`.

Mock providers only.
