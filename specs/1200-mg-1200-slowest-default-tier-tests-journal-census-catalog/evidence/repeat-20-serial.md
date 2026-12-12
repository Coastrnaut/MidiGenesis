# MG-1200 x20 proofs (FR-005, FR-019, FR-020)

Run 1 (slot-3, `ctest --repeat until-fail:20 -j 24`, 15 tests: the journal family without _3, the two big CLI tests,
test_review_hub and its qt-offscreen neighbours test_levels, test_role_views_dock, test_ab_audition; other slots' work
on the machine at the same time). Ended at 00:30 EST on 2026-12-11 by a Windows Update reboot (LastBootUpTime 00:30:50):
the journal shards' last attempts were killed then, so their "Failed" lines at the end of the log are the reboot.

| test | clean runs before the end | result |
|---|---|---|
| governance.r6_journal_reference | 20/20 | clean |
| governance.r6_journal_kill_points, _2, _4, atomic | 16-17 | clean until the reboot (rerun: run 2) |
| governance.r6_journal_kill_points_5.._8 | 19 each | clean until the reboot (rerun: run 2) |
| test_levels, test_role_views_dock, test_ab_audition | 20/20 | clean |
| test_review_hub (qt-offscreen lock, 37ce968cf in) | 3, then FAIL | shellSectionSurvivesRestart: currentSection "history" after a restart; stays RUN_SERIAL with this reason |
| cli.r6_studio_client_cli_parity (own TEMP root, not serial) | 2 (612 s, 366 s), then timeout at 900 s | stays RUN_SERIAL: CPU contention observed |
| cli.r6_operator_authored_replay (own TEMP root, not serial) | 9 (113-538 s) | clean until the reboot (rerun: run 2) |

Run 2 (2026-12-11 morning, same command for the journal family without _3 plus cli.r6_operator_authored_replay, beside
gate G-R8-1 running on the machine, the "build runs beside" condition): the journal family is accepted in the 8-shard layout.

| test | result |
|---|---|
| governance.r6_journal_reference, _atomic, kill_points, _2, _4, _5, _6, _7, _8 | 20/20 each, clean (FR-005 met; no 4-shard fallback) |
| cli.r6_operator_authored_replay | timeout at 900 s beside the gate; stays RUN_SERIAL with this observed reason (FR-019) |
