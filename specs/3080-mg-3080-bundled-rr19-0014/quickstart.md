# Quickstart: MG-3080

1. Build: `cmake --build --preset agent-ninja-release --target mg_core_tests midigenesis_studio_core` (through the token).
2. Answer key and planted faults: `ctest --preset agent-ninja-release -R "^backlog\.rr19_0014\.ac01$"` prints
   `mg3080_audit_cost_check ac1: OK`.
3. Export bytes unchanged: `ctest --preset agent-ninja-release -R "^cli\.r6_audit_export$"` passes against the committed golden.
4. By hand: `midigenesis_studio_core studio audit export AUDIT.json --out calls.jsonl --params "{\"reservations\":[{\"seq\":2,\"usd_ceiling\":0.5}]}" --json`
   and read `result.cost`.
