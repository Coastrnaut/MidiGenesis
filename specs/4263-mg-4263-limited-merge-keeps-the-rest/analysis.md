# Analysis: MG-4263 (spec, plan, tasks at 6fd5786f77 plus this file; 2026-12-23)

No `.specify/extensions.yml`, so no hooks. Read-only pass; findings go to the next spec, plan or tasks edit.

## Findings

| ID | Category | Severity | Location | Summary | Recommendation |
|---|---|---|---|---|---|
| C1 | Coverage | MEDIUM | spec FR-011; tasks | Older programs opening and merging a new-style workspace has no task with a test; only the plan states the format stays the same | Add a check in merge_rest_check.cpp that reads a new-style partial merge with the schema of 2545c2dbc6 (no new table, one parent, plain metadata), or name it as checked by review only |
| C2 | Consistency | MEDIUM | plan D2 | The commit kind of the partial merge is left open ("Approval as in MG-508 or a manual-edit kind, chosen in implement"); the history view and the cleanup reason depend on it | Decide before T007: read WorkspaceService::commit's kind rules first, record the choice in plan D2 |
| C3 | Consistency | LOW | spec FR list | FR-014 sits between FR-005 and FR-006 (added after reader C) | Leave the ids stable; note the order in the next spec edit |
| U1 | Underspecification | MEDIUM | plan D4, tasks T019 | How far back the older-workspace check looks: the plan says "the merge M whose merge parent is the common version"; several older limited merges of the same draft in one chain are not described | State in D4 that each full-parent merge of a version of that draft between the common version and the target head is checked, newest first (T017's chain case covers it) |
| U2 | Underspecification | LOW | data model | "A full merge of a draft drops the entries of that draft's versions" is in the data model only, not in the spec | Add to FR-006 in the next spec edit, or keep as a plan rule |
| A1 | Ambiguity | LOW | spec FR-009 | "every place that shows or uses whether a draft is merged" is open-ended; research lists the places at 2545c2dbc6 | FR-009 points to research's table as the closed list |
| E1 | Coverage | LOW | SC-006 | SC-006 counts "places" but only the cleanup (T021-T023) and the next merge (T004) are tested; archive, branch lists, ahead/behind conclude nothing today (research) | Fine; T023 also reads the history scope |
| D1 | Constitution | none | plan Constitution Check | Qt-free core kept (changes in src/workspace and src/orchestration); no provider, no network; window only shows the core's reply | none |

## Coverage

| Requirement | Tasks | Notes |
|---|---|---|
| FR-001 rest not recorded as merged | T006, T007, T004 | all kinds (reader C) in T004 |
| FR-002 later merge takes the rest | T004, T017 | new and older records |
| FR-003 complete limited merge is complete | T004 | `ws.merge.nothing` afterwards |
| FR-004 name what stays | T009, T011, T012 | command line and window |
| FR-005 missing track or bars | T010, T011 | reason only for `--track 99` (reader C) |
| FR-006 decided remembered | T013, T014, T015, T016 | hash, version, key only |
| FR-007 older workspaces, unclear | T017, T018, T019 | |
| FR-008 leave out again = decided | T020 | window |
| FR-009 places that show merged | T021-T023, research table | see A1 |
| FR-010 locks strict | T026 | |
| FR-011 older programs | none | C1 |
| FR-012 no export, no detach, no musical change | T024, T025 | merge.numbers finding reported |
| FR-013 cleanup keeps a draft with a rest | T021, T022, T023 | planted fault in T021 |
| FR-014 nothing_taken names notes outside | T010, T011 | reader C |
| SC-001 | T004 | research's case |
| SC-002 | T017 | chain, mixed records |
| SC-003 | T009 | planted: empty list |
| SC-004 | T013 | planted: asked again |
| SC-005 | T017, T018 | planted: check off |
| SC-006 | T021, T023 | E1 |
| SC-007 | T004, T009, T013, T017, T021 | five planted faults |
| SC-008 | T021 | |
| US1 | T004-T008 | |
| US2 | T009-T012 | |
| US3 | T013-T016 | |
| US4 | T017-T020 | |
| US5 | T021-T023 | |

Unmapped tasks: T001 (bind), T027 (generated references), T028 (build and run): setup and polish.

## Metrics

14 FR, 8 SC, 5 stories, 28 tasks. Coverage 13 of 14 FR (93%), 8 of 8 SC. Ambiguities 1, duplications 0, critical 0.

## Folded (2026-12-23, after this pass)

C1: task T029. C2: plan D2 takes `approval` (service.cpp:550-555 refuses `merge` without merge parents). U1: plan D4 checks
every full-parent merge of a version of the draft, newest first.

## Next

No critical findings. Before implement: settle C2 in plan D2, add C1's task, word U1 into D4. Then implement after
batch Q's gate and the bind (T001).
