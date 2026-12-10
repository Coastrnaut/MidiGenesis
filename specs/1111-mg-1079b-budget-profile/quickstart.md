# Quickstart: MG-1079b validation

From the slot root, through the build and test tokens (CLAUDE.md):

1. Build: `cmake --build --preset agent-ninja-release --target budget_limits_check test_real_validation_budget mg_core_tests`.
2. Core: `ctest --preset agent-ninja-release -R "^core\.(budget_|key_ring)"` — profile parse (17 malformed classes and a
   good profile), share open/closed/other hash, key-ring hard-stop override.
3. Tool: `ctest --preset agent-ninja-release -R "^test_real_validation_budget$"` — (11) no profile byte-identical,
   (12) profile cap and end, (13) owner-only share, (14) dispatch sha, (16) album limit priced.
4. Expected: all pass with no key, credential store entry or network (mock runs, temporary ledgers).
