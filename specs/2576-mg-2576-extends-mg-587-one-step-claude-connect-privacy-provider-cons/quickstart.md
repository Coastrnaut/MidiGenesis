# Quickstart: MG-2576

Build `mg_core_tests` and `mg_studio_tests` (agent-ninja-release) and run:

```text
ctest --preset agent-ninja-release -R "^backlog\.r8_303\.ac0[1-4]"
```

Expected: `mg2576_connect_reopen_check reopen: OK` and `... flow: OK`; each mode prints its planted reverted decision as
`planted fault (...): caught`. See [contracts/connect-reopen.md](contracts/connect-reopen.md).

The studio tests (offscreen, MOCK model lists, scripted detection) drive the window: `backlog.r8_303.ac03_studio_reopen_holds_retired_model`
(the kept list written at connect, the reopen question, the held next AI step and the offered model after Yes) and
`backlog.r8_303.ac04_studio_connect_entries` (File > Connect AI and the settings AI section give the same steps).

Since 2026-12-25 `ac04_studio_connect_entries` covers File > Connect AI only: the settings button was taken out until T014 is settled (T015).
