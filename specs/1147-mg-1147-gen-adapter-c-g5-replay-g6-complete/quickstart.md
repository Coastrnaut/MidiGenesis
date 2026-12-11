# Quickstart: validating MG-1147

Prerequisites: MG-1145, MG-1146, MG-1134, MG-1133, MG-1101 merged on the branch; Release build in the slot
(`agent-ninja-release`, through the build token). Never during a quiet window; never in the frozen bin-root.

1. Tests (through the test token):
   `ctest --preset agent-ninja-release -R "^gen\.(replay_no_cache|mock_f16_complete)$" --timeout 900`
   Expected: both pass. `gen.replay_no_cache` covers byte-equal replay on fixture sets A and B, the planted cross-cell
   cache hit failing, and the census rerun byte-equal. `gen.mock_f16_complete` covers 16/16 complete with spy 0, the
   planted 15/16 run failing with the window named, the worst-case request vs ceiling, and receipts == tool calls with a
   planted missing receipt failing.
2. Regression (SC-005): `ctest ... -R "^(fullsong|core\.final_turn|core\.role_tool_use|cli\.studio\.toolsafety)"` and
   `^(governance|docs)\.` pass unchanged.
3. Manual check of the CLI (temp folder): run the mock F16 command of contracts/mock-f16-verdict.md, then
   `real_validation gen-replay --run <dir>`; expect exit 0 both times and `sends_real` 0.
