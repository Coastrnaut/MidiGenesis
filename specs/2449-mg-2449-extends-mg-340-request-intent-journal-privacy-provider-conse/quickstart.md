# Quickstart: MG-2449

Offline only: planted stores, the local stand-in sender and the mock provider. No provider is contacted.

1. Build the targets: `mg_core_tests mg_qt_tests midigenesis` (through the build token, `--target`).
2. Run `ctest --preset agent-ninja-release -R "^(backlog\.r8_176\.ac0[1-4]|cli\.r8_176_requests_history|test_workspace_crash)$"`.
   Expect `intent_history_check: OK` for ac01..ac03 and the QTest slot `historyOrderAfterKill` passing for ac04.
3. Planted reversion: with `roleAllowance` returning the role remainder only, ac01 fails; with `receipt_route` not
   written, ac02 fails.
4. CLI read-out on a planted song: `studio budget allowance ... --json` shows `reason`; `studio requests history ...`
   lists rows in chain order. See contracts/intent-history.md.
