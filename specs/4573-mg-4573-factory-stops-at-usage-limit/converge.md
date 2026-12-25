# Converge (first look, the builder's own): MG-4573

Date 2026-12-24. Commit: feat/t1-parts-b 755f93ebdc (built and run in slot-4). Outcome: FR-001..FR-003, FR-005..FR-008 and SC-001, SC-002 have code
and passing tests; FR-004 and SC-003 hold for the command output and `factory status`; the Run page part (T011, `gui.factory_run_page_usage_headroom`)
is left out because the MG-4572 runner has not landed. Planted faults: C:/GIT/MidiGenesis-tmp/spec-handover/planted-4573-*.patch, red logs in
spec-handover/4573-plants-run-2026-12-24/.

| Item | Entry point | Test (exact ctest name) | State |
|---|---|---|---|
| FR-001 | src/ai/factory/factory_run.cpp:1189-1199 (gate, after checkUsage), `usageHeadroom` :620 | `cli.factory_usage_headroom` (93%: 0 sends for cell 3), `core.factory_usage_estimate` | passes; red with planted-4573-figure-only |
| FR-002 | `usageEstimate` factory_run.cpp:578 (settled records of this arm, largest after-before above 0; else the arm's `usage_points_per_song`, src/ai/factory/factory_spec.cpp:77) | `core.factory_usage_estimate` | passes; red with planted-4573-unsettled-counted |
| FR-003 | factory_run.cpp:1044 (`reachHeadroom`), :1822 (the wait resumes only with room) | `cli.factory_usage_headroom` (--wait-for-reset, then cell 4 sent once) | passes; red with planted-4573-send-after-pause |
| FR-004 | factory_run.cpp:620 (message), src/cli/factory_batch_cli.cpp:481 (`factory status` line) | `cli.factory_usage_headroom` (output, status, one usage_headroom event) | passes for output and status; Run page left out (T011) |
| FR-005 | the refused cell gets no attempt folder | `cli.factory_usage_headroom` (run again at 93%: 0 sends) | passes |
| FR-006 | no change below the limit | `cli.factory_usage_headroom` (85%: 1 send), `core.factory_run`, `cli.factory_auto_usage`, `cli.factory_reset_wait` | passes |
| FR-007 | docs/cli/README.md, section "Song factory: automatic usage readings (MG-3769)" | `docs.factory_usage_headroom_text` | passes |
| FR-008 | no option added | `cli.factory_usage_headroom` (--ignore-headroom, --force, --override-usage refused; help has no "headroom") | passes |
| SC-001 / SC-002 | as FR-001 / FR-006 | `cli.factory_usage_headroom` | passes |
| SC-003 | output and status as FR-004 | `cli.factory_usage_headroom` | 2 of 3 places; the Run page waits for MG-4572 |

US2 scenario 2 ("no estimate yet"): factory_run.cpp:1178; `cli.factory_usage_headroom` (96% before any song: paused by the figure, the line says so).

User path (B13.6), as built:
```
PATH      midigenesis_ws factory run --arm ARM.json --pool POOL.json --run DIR --auto-usage --fake-claude (fake program)
INPUT     2 settled cells of 4 points each; the planted report says 93% five-hour; pause limit 95
SEES      exit 4; "five-hour usage 93% + about 4 points for one song (the largest use of one song so far) would pass the limit 95%; cell 3 was not started; nothing was sent"
STORED    one usage_headroom event; cell 3 pending in factory status; no cells/003/attempt-1
KILL      the same command again: 0 sends for cell 3, the same line
NOT       85%: cell 3 sent once
TEST      cli.factory_usage_headroom
```
Not tested at the binary level: `--jobs 2` with a song still going (the core test `core.factory_usage_estimate` covers the count of two estimates).
The test reads usage without a shared reading: a shared reading answers the after-send read with the reading before the send, so no song would
show a use; that is MG-3929 behaviour and is not changed here.

Fix after the product run (4e294559ad): a song refused at the limit gave its reading after it (the limit) as one song's use, so
with `--wait-for-reset` the run waited for ever after a limit refusal (`core.factory_reset_wait` timed out). A refused song now gives no
estimate (writer's decision: a refusal made no song; failed and uncertain songs still count, the careful side); `core.factory_usage_estimate`
has the refused case.
