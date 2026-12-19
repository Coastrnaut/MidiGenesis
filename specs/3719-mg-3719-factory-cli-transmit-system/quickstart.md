# Quickstart: validate MG-3719

From the slot root, after a Release build of the needed targets (`midigenesis_ws midigenesis mg_qt_tests mg_core_tests`):

1. `ctest --preset agent-ninja-release -R "^cli\.factory_cli_route$"` - expects `factory_cli_route: OK`; covers AC-1 (sheet cell with system text replied), AC-2 (in-process transmit mismatch refused, not started), AC-3 (api-key preflight and mismatch: reached_model false, model_served "", 0 tokens), AC-4 (plan prints the system block).
2. Targeted: `ctest --preset agent-ninja-release -R "factory|cli_send_guard|claude_cli|cli_studio|studio.*preview"`.
3. Plan stability: `midigenesis_ws factory plan --arm <copy of x3-diag/fresh/funk/arm.json> --pool <copy of pool.json> --run <tmp>` prints the same plan sha256 as `x3-diag/fresh/plan-funk.txt` (eb57ad9a...).
