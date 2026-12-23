# Analysis: MG-4159 (spec, plan, tasks cross-check)

## Findings

| ID | Category | Severity | Location | Summary | Remedy |
|----|----------|----------|----------|---------|--------|
| U1 | Underspecified | MEDIUM | tasks.md T015; src/cli/studio/studio_branch.cpp:265-268 | The report is already put beside any merge error (`inv.errorResult = *act.report`), so T015's studio_branch.cpp part is no work | T015 changes only src/cli/studio/studio_core.cpp:230 (the refused list) |
| I1 | Inconsistency | LOW | src/workspace/selective_merge.cpp:940; spec FR-006 | `ws.merge.nothing` exists already (the source is already part of the target, refused before staging); the new code must not be confused with it | keep `ws.merge.nothing_taken` (staged, report beside), and name the difference in the code comment |
| C1 | Coverage | MEDIUM | spec FR-003 (constraints); tasks T008 | the tests change no intent constraint, so the `constraint:` name has no AC test | AC-1..4 name chord, energy and setting only; constraints are named by the same loop as chords; covered by code reading in converge, noted as not tested by an AC |
| C2 | Coverage | LOW | spec US1 s3 (setting `locked`) | a setting refused by the lock trial is not in a test | takeWhole's lock path is MG-3563's and is tested there (tempo); noted |

No constitution conflict (mg_core stays Qt-free: selective_merge.cpp and merge_action.cpp are core files that already do not include Qt).

## Coverage (FR / SC / AC → tasks → code and tests)

| Key | Tasks | Code (file:line, before the change) | Test |
|-----|-------|------|------|
| FR-001 whole song takes chords, sections | T005 | src/workspace/selective_merge.cpp:694, :705 (`if (scope.chords)`, `if (scope.sections)`) | backlog.mg4159.ac01, ac02_window |
| FR-002 settings taken or named | T006 | src/workspace/selective_merge.cpp:727-771 (song-wide block, takeWhole :733) | backlog.mg4159.ac01, ac03 |
| FR-003 outside the scope named | T009 | src/workspace/selective_merge.cpp:693-724 | backlog.mg4159.ac02 |
| FR-004 preview = apply | T004 | src/workspace/merge_action.cpp:191-195, src/cli/studio/studio_branch.cpp:236 (dry run applies to a copy) | backlog.mg4159.ac01 |
| FR-005 window | T010, T011 | src/gui/merge_dialog.cpp:92-104 (scope), :49 (label) | backlog.mg4159.ac02_window |
| FR-006 nothing taken refused | T014, T015 | src/workspace/merge_action.cpp:196-200; src/cli/studio/studio_core.cpp:230 | backlog.mg4159.ac04 |
| FR-007 what a setting is | T006 | src/workspace/selective_merge.cpp:441-465 (setTrackFacts keys) | backlog.mg4159.ac01 (pad_bass_guard) |
| SC-001 / AC-1 | T004-T006 | as FR-001, FR-002 | backlog.mg4159.ac01 |
| SC-002 / AC-2 | T008-T011 | as FR-003, FR-005 | backlog.mg4159.ac02, ac02_window |
| SC-003 / AC-3 | T012 | selective_merge.cpp decide() for chords and sections; FR-002 for settings | backlog.mg4159.ac03 |
| SC-004 / AC-4 | T013-T015 | as FR-006 | backlog.mg4159.ac04 |
| SC-005 planted faults | T004, T008, T010, T012, T013 | each test | each test's planted step |

Metrics: 7 FR + 5 SC, 18 tasks, coverage 100%, 0 ambiguities, 0 duplicates, 0 critical.

Next: implement (fold U1 and I1).
