# Quickstart: MG-1043

1. `kit operations --out ops.json`; `kit plan` on `tests/evidence/kit/plans/eight-arm.json` with master seed 20261209
   → each brief's order equals `goldens/eight-arm-order.json`.
2. `kit run --plan plan.json --run-dir <tmp>/r1` in mode `mock` → result spy `real_sends` 0.
3. Same with the definition set to `paid` → exit 7 `authorization_missing`, attempts `not_run`.
4. `--environment env/tool-version-changed.json` → all attempts `not_run`, `environment_mismatch: tool_version`.
5. Tests: `ctest --preset agent-ninja-release -R "^evidence\.r8_kit_ops_"` through the test token.
