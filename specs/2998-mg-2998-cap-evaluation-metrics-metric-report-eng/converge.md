# Converge draft (writer): MG-2998 (group-6 build agent)

Date: 2026-12-23. Commit: the group-6 branch commit that adds this file (feat/group-6-evaluation, from integ/gate-2 50da34ec22).
Outcome (writer's draft; the outside converge after the build decides): converged by reading (no task appended; T004-T009 runs and lists still open). Nothing built or run yet (no builds before the end of gate 2): every row below is met by reading only; task boxes stay open until the agent's own build and test logs exist. All tests named here carry no `history` or `full` label (gate tier).
Deviation: validateCoverage returns Status (the project's Result<Unit>), not Result<void> as plan.md wrote; behaviour as specified.
Plants: planted-2998-{no-sum,failed-as-missing,no-condition}.patch.

Caller chain: `midigenesis_ws studio metrics batch --list L --all --out T --coverage C` -> catalog row src/cli/studio/studio_metrics_batch.cpp:226 ->
cmdMetricsBatch (:38) -> refusal of an existing coverage file (:94-96) -> analysis::metricsBatchCoverage (src/analysis/metrics_batch.cpp:274)
-> metricsBatchCoverageText (:303) -> written at studio_metrics_batch.cpp:139.

| Item | Code | Registered test |
|---|---|---|
| FR-001 opt-in output | studio_metrics_batch.cpp:94, :139 | cli.metrics_batch B10 (tests/cli/CMakeLists.txt:1902) |
| FR-002, FR-003 one line per metric, counts from the table rows; SC-001 | metrics_batch.cpp:274 | backlog.mg_2998.ac01_eligible_missing_condition (tests/core/CMakeLists.txt:2273) |
| FR-004 scorer digest, row count, unit | metrics_batch.cpp:303 | same test |
| FR-005 unchanged without the request | no change outside the coverage branch | cli.metrics_batch B10 (table equals B2) |
| SC-002 planted reports | metrics_batch_check coverage-planted | backlog.mg_2998.ac01_planted (4 rejected) |
| SC-003 under 5% extra time | timed in B10 | cli.metrics_batch (to run) |

```
PATH   command: midigenesis_ws studio metrics batch --list list.tsv --all --out t.tsv --coverage cov.tsv --json
INPUT  a list of one song and one missing file
SEES   exit 0; the summary names both files
STORED t.tsv and cov.tsv (one line per registered metric; counts add up to the rows)
KILL   a second run onto the existing cov.tsv is refused before scoring (exit 7, studio.output.exists): both files byte-identical, no new table
NOT    the run without --coverage: no coverage file, table as before
TEST   cli.metrics_batch B10 and cli.group6_evaluation_e2e (gate tier), run midigenesis_studio_core / midigenesis_ws
```
