# Converge draft (writer): MG-2420 (group-6 build agent): PART

Date: 2026-12-23. Commit: the group-6 branch commit that adds this file (feat/group-6-evaluation, from integ/gate-2 50da34ec22).
Outcome (writer's draft; the outside converge after the build decides): PART. Nothing built or run yet (no builds before the end of gate 2): every row below is met by reading only; task boxes stay open until the agent's own build and test logs exist. All tests named here carry no `history` or `full` label (gate tier).
No product PATH: the extension block is produced by the test tool `validity_tool extended REPO [--out FILE]`
(tests/tools/validity_tool.cpp:101) -> analysis::validityExtension (src/analysis/metric_validity.cpp:787) -> extensionToJson (:803).
FR-006 already splits the studio display to a later id; by the acceptance template's rule 4 the points are not counted as met
until a released command or window shows them. Not done under rule 9: tasks T011/T012 ask for evidence/results.md in the spec
folder (no logs or notes in the repository); plants are patches instead: planted-2420-{no-direction-check,pooled-only,combined-only}.patch.
Deviation: the JSON adds "piece" and "status" keys beyond the contract.

| Item | Code | Registered test (tests/core/CMakeLists.txt:288-295) |
|---|---|---|
| FR-001, SC-001 direction on every row | metric_validity.cpp directionOf | backlog.r8_147.ac01 |
| FR-002, SC-002 stratified beside pooled | stratifiedRanking | backlog.r8_147.ac02 |
| FR-003, SC-003 per-track rhythm reading | perTrackRhythm | backlog.r8_147.ac03 |
| FR-004, SC-005 old numbers unchanged | extension only on request (FR-005) | metrics.validity_report |
| SC-004 planted | the three patches | to run |
| SC-006 under 2 s | timed in ac01 | backlog.r8_147.ac01 |
| FR-006 studio display | none | split, not met |

```
PATH   none released yet (test tool validity_tool only); the studio display is a later id (FR-006)
INPUT  the repository's validity fixtures
SEES   -
STORED -
KILL   not applicable
NOT    -
TEST   backlog.r8_147.ac01..ac03 call the library in process, not a PATH
```
