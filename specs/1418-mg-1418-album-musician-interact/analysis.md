# Specification Analysis Report: MG-1418

Cross-check of spec.md, plan.md, tasks.md, data-model.md and the contract (2026-12-12).

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| A1 | Constitution | MEDIUM | plan §Constitution V | Tests are written before code but not run (owner direction) | Closed 2026-12-21: T012 ran the tests |
| A2 | Coverage | LOW | spec SC-003, tasks T005 | "every existing output unchanged" rests on the default flag; the new test checks one request, the existing MG-1066/1067 tests (unchanged) cover the rest | Accepted; the default leaves the code path untouched |
| A3 | Coverage | LOW | spec FR-006, FR-007 | Met in other lanes | Requests (T009), then wired in T013-T016; the AC-3 test name is kept |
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

## Coverage by MUST half (lead rule 2026-12-13 02:17)

Tests: `core.arrangement.transitions_toggle` (TT, tests/core_standalone/transitions_toggle_check.cpp),
`core.album_relation_plan_intended` (RP, tests/album/checks/relation_plan_intended_check.cpp), `cli.song_from_source`
(SFS), `cli.studio.album_sequence_user_profile` (UP, tests/cli/studio/album_export/studio_album_export_check.cpp).
Written and compiled, not run.

| Requirement | Half | Test |
|---|---|---|
| FR-001 transitions switch | on by default | TT 5 (default equals explicit on) |
| | with it on, outputs byte-identical | TT 5; the unchanged MG-1066/1067 tests |
| FR-002 switch off | every planned transition left out (Drums fills, Transitions pickups) | TT 2 |
| | no other note changes; bytes equal the all-"none" plan | TT 1, TT 2, planted TT 3 |
| FR-003 | report names each join left out | TT 4, SFS 3 |
| | diagnosis treats no join as a transition window | TT 4 |
| FR-004 `intended` | accepted (round trip) | RP 1 |
| | written only when true (unmarked plans keep their bytes) | RP 1, RP 2 |
| FR-005 | non-boolean refused with ws.album.relations.schema | RP 3 |
| | no other validation changes | RP 4 |
| FR-006 relations report | `intended` and its note on a marked seam only | RP 5 |
| | seam values unchanged | RP 5 |
| | `studio lab seam-table` byte-identical | missing (the seam table does not read the plan's mark; added to the requests for the lead's studio tests) |
| FR-007 (amendment 001) user profile | ranks orders, meeting every band when an order can | UP (chosen_meets_bands, core cross-check) |
| | none meets: fewest breaks, breaks listed | UP (unmeetable profile, 2 breaks) |
| | bad file refused (`ws.album.order_profile_file`; unreadable: `studio.io.album`) | UP (unknown band; schema, name, no bands, low > high, not a pair, no band, not JSON; a missing file), added 2026-12-13 |
| | with `--order-profile` refused (`ws.album.order_profile`) | UP |
| AC-2 (amendment 2026-12-12) `song-from-source` | builds; same build twice byte-identical | SFS 2 |
| | malformed plan refused, exit 5 | SFS 4 (bad bars, not a sections object, unknown role) |
| FR-008 | deterministic | TT 5, SFS 2 |
| | offline, Qt-free core | the core build and `governance.qt_free_core` |
