# Converge MG-1372
Date: 2026-12-24 · Branch: feat/group-21-roles (slot-8) · Outcome: built, own tests green in the slot; reach gap below
Test log: C:/GIT/MidiGenesis-tmp/slot8-g21/t3.log (after the integ/rolling merge 635d5b5629; 132 of 133 passed, the failure is MG-2464 ac01) (slot build, Release). Built together with MG-1374 (same role.cpp lines).

| ID | Entry-point caller (file:line chain) | Test | Gap |
|----|----|----|----|
| FR-001 | role request -> `orchestration/roles/role.cpp:90` (tool loop guard counts a sent turn without usage at its sent limit), single path in `askProvider` -> `Coordinator::account` `orchestration/coordinator.cpp:586` | backlog.cap_0086.ac01_measure_unreported_token_usage_limit | - |
| FR-002 | `coordinator.cpp:586` sums `unreportedCalls`, `outputTokensBound` | same | - |
| FR-003 | `coordinator.cpp:1247-1248` writes `unreported_calls`, `output_tokens_bound`, `output_tokens_observed: null` only when the count > 0 | same | - |
| FR-004 | `role.cpp:86` `wasSent` (failed before sending adds nothing) | same (refused-before-send case) | - |
| FR-005/006/011 | `orchestration/usage_measure.cpp` `compareUsage`, `usageMeasureProblems` | same (six comparisons, planted P1-P3) | library only: no CLI command reads an independent figure yet |
| FR-007/SC-004 | keys added only when the count > 0, so old records keep their bytes | same (all-reported case: no new keys) | - |
| FR-008/010 | budget stop unchanged; input sum unchanged | same | - |
| FR-009 | scripted providers only | same | - |

Deviation (lead decision, reversible): the session case runs through `Coordinator` with providerCallsPerSession = 2; its bound is the sum of
the limits actually sent, not the literal 2048 of the single-role case.

## Acceptance (AC-1)
```
PATH   library: a coordinator session (Coordinator::run -> toJson "usage"); no CLI flag shows it yet
INPUT  a scripted provider that reports no usage on 2 calls sent at limit 1024
SEES   usage.unreported_calls 2, output_tokens_bound 2048, output_tokens 0, output_tokens_observed null
STORED nothing new on disk (session record keys only when the count > 0)
KILL   not applicable (nothing paid; scripted)
NOT    an all-reported run: no unreported keys, output_tokens 500 as reported
TEST   backlog.cap_0086.ac01_measure_unreported_token_usage_limit (calls the role path and the coordinator, not the CLI)
```
Plant: C:/GIT/MidiGenesis-tmp/spec-handover/planted-1372-unreported-not-counted.patch. Red: the plant first stayed green (C:/GIT/MidiGenesis-tmp/slot8-g21/plants/red-A-ctest.log: the check never ran a tool loop without usage, so the loop guard's count was untested). Finding fixed in the test (46c2c3b016: a two-turn tool loop without usage must count both turns at their sent limits); with the plant the check is red, 'tool loop: every unreported turn counted at its sent limit (0 calls, bound 0, sent 2048)' (C:/GIT/MidiGenesis-tmp/slot8-g21/plants/red-B-ctest.log). Green after revert: C:/GIT/MidiGenesis-tmp/slot8-g21/plants/green-ctest.log (27 of 27, 12-25). Plants applied together in one build with the others of group 21 (disjoint files; C:/GIT/MidiGenesis-tmp/slot8-g21/plants/red-A.patch).
