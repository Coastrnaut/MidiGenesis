# Converge draft (writer): MG-3044 (group-6 build agent)

Date: 2026-12-23. Commit: the group-6 branch commit that adds this file (feat/group-6-evaluation, from integ/gate-2 50da34ec22).
Outcome (writer's draft; the outside converge after the build decides): converged by reading (no task appended; runs and lists open). Nothing built or run yet (no builds before the end of gate 2): every row below is met by reading only; task boxes stay open until the agent's own build and test logs exist. All tests named here carry no `history` or `full` label (gate tier).
Note: tasks.md T007 names one registration; two are registered (core.metrics_batch_lead_states and _planted) so the planted
check of FR-005 has its own name. Plants: planted-3044-{no-match-as-invalid,missing-as-mapped}.patch.

Caller chain: `midigenesis_ws studio metrics batch --list L --all --lead-lane-from MAP --out T` -> catalog row
src/cli/studio/studio_metrics_batch.cpp:226 -> cmdMetricsBatch (:38) -> analysis::scoreBatch -> scoreBatchEntry, analysis::leadLookup
(src/analysis/metrics_batch.cpp:116, called at :189; not_looked_up at :175/:182) -> analysis::leadStateCounts (:129) -> summary
lead_states (studio_metrics_batch.cpp:122-126, :153).

| Item | Code | Registered test |
|---|---|---|
| FR-001 one state per listed song; SC-001 | metrics_batch.cpp:116, :175, :182 | core.metrics_batch_lead_states (tests/core/CMakeLists.txt:2266) |
| FR-002 "error: melody-track: <state>: <why>" | metrics_batch.cpp:189 | same test; cli.metrics_batch B4 |
| FR-003 lead_states only with a lead map | studio_metrics_batch.cpp:122, :153 | cli.metrics_batch B4 (c4.tsv run without a map has none) |
| FR-004, SC-003 values and columns unchanged | no column added | cli.metrics_batch (tables byte-identical) |
| FR-005, SC-002 planted reports | leadStateDefects | core.metrics_batch_lead_states_planted (:2269) |

```
PATH   command: midigenesis_ws studio metrics batch --list list.tsv --all --lead-lane-from map.tsv --out t.tsv --json
INPUT  song.mid mapped to a track it does not have (NO_SUCH_TRACK), and a missing gone.mid
SEES   exit 0; result.lead_states mapped 0, missing 0, no_match 1, invalid 0, not_looked_up 1
STORED t.tsv; the song's status "error: melody-track: no_match: ..."
KILL   not applicable (nothing paid; the table write is refused on rerun, exit 7)
NOT    the same run without --lead-lane-from: no lead_states key
TEST   cli.group6_evaluation_e2e and cli.metrics_batch (gate tier), run the binaries
```
