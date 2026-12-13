# Specification Analysis Report: MG-1418

Cross-check of spec.md, plan.md, tasks.md, data-model.md and the contract (2026-12-12).

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| A1 | Constitution | MEDIUM | plan §Constitution V | Tests are written before code but not run (owner direction) | Recorded deviation; T012 deferred run |
| A2 | Coverage | LOW | spec SC-003, tasks T005 | "every existing output unchanged" rests on the default flag; the new test checks one request, the existing MG-1066/1067 tests (unchanged) cover the rest | Accepted; the default leaves the code path untouched |
| A3 | Coverage | LOW | spec FR-006, FR-007 | Met in other lanes | Requests (T009); the AC-3 test name is kept |
| A4 | Consistency | LOW | data-model, contract | Contract and data model agree: boolean, absent = false, written only when true | None |

**Coverage**

| Requirement | Tasks |
|---|---|
| FR-001 | T002, T005 (scenario 5) |
| FR-002 | T003, T005 (1-3) |
| FR-003 | T003, T004, T005 (4) |
| FR-004 | T006, T007, T008 (1-2) |
| FR-005 | T007, T008 (3-4) |
| FR-006, FR-007 | T009 (requests) |
| FR-008 | T010 (Qt-free core build) |
| SC-001..SC-004 | T005, T008 |

**Metrics**: 8 FR, 4 SC, 12 tasks, coverage 100% (2 by request), 0 critical, 0 high, 0 ambiguities, 0 duplications.

**Next**: implement.

## Make-up analysis (2026-12-13, /speckit-analyze run through the Skill tool)

The spec, plan, tasks and contract of MG-1418 were first written directly, beside the code, not through the Spec Kit skills; the checklist, analyze and converge steps were run afterwards on 2026-12-13 at the lead's request.

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| M1 | Consistency | LOW | analysis A3, coverage row FR-006/FR-007 | Says "met in other lanes (requests)"; the 2026-12-12 amendment and T013-T015 built them here | Superseded by this note and amendment 001; coverage FR-006 T013, FR-007 T015 |
| M2 | Conflict | MEDIUM | spec FR-007 vs 2026-12-12 amendment AC-3 | "keep only orders meeting the bands" vs ranking with weighted breaks | Resolved by amendment 001 (ranking; the code ranks) |
| M3 | Consistency | LOW | contract (report shows `true|false`) vs amendment AC-1 (key only when true) | Wording conflict | Resolved by amendment 001 |
| M4 | Coverage | LOW | amendment 001 AC-2 refusals | `cli.song_from_source` part 4 plants a bad-bars plan and a non-object plan; an unknown role in a section is not planted | Converge adds a test task |

Constitution: no conflict (principle V deviation by owner direction, as A1). Coverage: 8 FR, 5 SC (SC-005 from amendment 001), 16 tasks; every requirement has a task; 0 critical, 0 high.

Converge (2026-12-13): code matches FR-001..008 and both amendments (transitions off at src/arrange/song_from_source.cpp:382 and :466; intended parsed and written only when true; report key only when true); one test task appended and done (T017, unknown role).
