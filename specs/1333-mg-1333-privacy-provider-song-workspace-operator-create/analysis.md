# Specification Analysis Report: MG-1333 (speckit-analyze, 2026-12-22)

Artifacts: spec.md, plan.md, tasks.md, research.md, data-model.md, contracts/endcheck.md; constitution 3.1.0.

| ID | Category | Severity | Location(s) | Summary | Recommendation | Fix |
|----|----------|----------|-------------|---------|----------------|-----|
| C1 | Coverage | MEDIUM | spec FR-009; tasks T012 | The old route (record without `model_pinned`) is implemented by T012 but no test case proves it. | Add an `old_record` case. | Fixed: T009 gains case `old_record`. |
| C2 | Coverage | MEDIUM | spec User Story 2 scenario 4; tasks T009 | "A cell with no attempt" (`attempts.missing`) and a recovered-uncertain last attempt have no test case; F4 covers only `sending`. | Add cases. | Fixed: T009 gains `missing_attempt` and `recovered_uncertain`. |
| C3 | Coverage | MEDIUM | spec Edge Cases (replied without hash; held/joined); tasks T013 | No test for `artifacts.no_recorded_hash` or for a joined reply's second hash. | Add cases. | Fixed: T013 gains `no_recorded_hash` and `joined_reply` (mock turns script as in factory_run_check.cpp:490). |
| C4 | Coverage | MEDIUM | spec FR-004 (`model.mock_in_real_arm`) | No test for a mock attempt in a non-mock arm. | Add a case by editing a copy's pin route. | Fixed: T009 gains `mock_in_real_arm`. |
| C5 | Coverage | LOW | plan Performance Goals (300 cells < 10 s) | No task measures it. | Measure once at implement time and report; not a gated test (timing on shared slots is noisy). | Fixed: T017 records the time of a 300-cell mock block check. |
| C6 | Coverage | LOW | spec FR-012 | "Delivered song folders are not read" has no task; it holds by construction (every path is built from `runDir`). | Note only. | Noted in T014 (paths built from `runDir`). |
| I1 | Inconsistency | LOW | spec "status table" / plan `status.tsv` / research "checkpoint summary" | Three names for the runner's summary. | Keep; spec FR-003 now names both the status table and the event log as the "runner's own checkpoint summary". | No change needed. |

No duplication, no unresolved placeholder, no constitution conflict (Qt-free core, offline, no send, privacy of the
report, honest mock labelling all hold).

**Coverage Summary**

| Requirement | Has task? | Task IDs |
|---|---|---|
| FR-001 | yes | T002, T003, T004 |
| FR-002 | yes | T009 (F2), T010 |
| FR-003 | yes | T006, T009 (F4, F5, missing, recovered), T011 |
| FR-004 | yes | T009 (F3, mock_in_real_arm), T012 |
| FR-005 | yes | T009 (F1), T013, T014 |
| FR-006 | yes | T013 (N1), T014 |
| FR-007 | yes | T003, T004 (snapshot, runner_busy) |
| FR-008 | yes | T004 (mock route only), plan constraints |
| FR-009 | yes | T009 (old_record), T012 |
| FR-010 | yes | T007, T008 |
| FR-011 | yes | T007, T008 |
| FR-012 | by construction | T014 |
| SC-001..SC-003 | yes | T004, T009, T013 |

**Metrics**: 12 FR, 4 SC (SC-004 is an outcome, not buildable), 17 tasks, coverage 100%, ambiguities 0, duplications 0,
critical 0.

**Next actions**: all findings fixed in tasks.md; ready for implement by a build agent (not run here).
