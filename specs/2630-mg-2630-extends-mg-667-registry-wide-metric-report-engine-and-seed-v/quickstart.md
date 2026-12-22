# Quickstart: MG-2630

Prerequisite: an agent Release build (`agent-ninja-release`) of mg_core_tests, midigenesis_ws and midigenesis_studio_core.

1. `ctest --preset agent-ninja-release -R "^backlog\.r8_357\.ac0[12]$"` → two passes: hand-computed two-sided statistics
   and difference intervals, null for unknown, sample statements on `evaluate.compare`, the role tool and MG-502 (its
   fingerprint unchanged); the planted all-step melody gives both rules undefined, the late-fill melody counts its answer
   late under gap fill only, and every fixture's shares equal the registered metrics.
2. `ctest --preset agent-ninja-release -R "^cli\.r8_357_analyze_(seeds_against|leaps)$"` → both commands match their new
   goldens on both hosts and repeat byte for byte (contracts/seed-compare-and-leaps.md).
3. Regression: `ctest -R "^(core\.r6_registry_report|core\.r6_seed_variance|cli\.r6_studio_analyze_seeds)$"` pass unchanged.
4. Governance: `ctest -R "^(governance\.(interface_index|r6_test_honesty|r6_role_subset_census)|cli\.r6_toolsafety_audit)$"`.
No step contacts a provider; every input is a fixture plan or a planted song.
