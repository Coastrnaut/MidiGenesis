# Quickstart: MG-1814 AC-1

1. Build: `cmake --build --preset agent-ninja-release --target midigenesis_ws` (through the build token).
2. Run: `midigenesis_ws studio bench run --params "{\"grid\":\"smoke\",\"warmup\":0,\"iterations\":2}" --json`.
3. Expect `result.edit_latency` with three entries, each with statistic, budget_ms and within_budget.
4. Test: `ctest --preset agent-ninja-release -R "^backlog\.cap_0315\.ac01_"` prints `edit latency check: OK`.
