# Tasks: A new part can be accepted while the song still has its plan (MG-4112)

**Input**: specs/4112-mg-4112-part-accepted-while-plan-exists/ (spec.md, plan.md, research.md, data-model.md,
contracts/plan-comparison.md, quickstart.md)
**Tests**: requested (spec FR-007: person's-way tests with a planted fault). Tests are written before the code.
**Branch**: fix/recheck-studio-2 (slot 7), built with MG-4053. Build and run wait for the lead's combined build.

## Phase 1: Setup

- [X] T001 Confirm the comparison and its callers in src/workspace/selective_merge.cpp (step 4, planOf) and the
  reproduction of research R1; note any drift in research.md

## Phase 2: Foundational

- [X] T002 Write the planted-fault patch `slot7-plant-4112.patch` in the scratch folder: under `MG_PLANT_MG4112` the
  conflict test uses today's "<state>:<hash>" values; never committed

## Phase 3: User Story 1 - A new part is accepted on a song that still has its plan (P1)

**Goal**: proposal acceptance, branch merge and the studio's promotion accept a part alternative with no plan question; the
plan is shown as detached.
**Independent test**: `backlog.mg4112.ac01_accept_on_command_line`, `backlog.mg4112.ac01_branch_merge`,
`backlog.mg4112.ac01_accept_in_studio`.

- [X] T003 [US1] Write tests/gui/test_mg4112_part_accepted_with_plan.cpp with a helper that runs `midigenesis_ws` in
  process (mg::wscli::run) and parses the JSON, and a helper that imports examples/morning_canon.mgl into a song folder in
  a QTemporaryDir and makes one part alternative (`studio part alternatives --track 4 --start-bar 0 --end-bar 2 --n 1
  --base-revision <head>`), returning the proposal id, its branch and main's head
- [X] T004 [US1] Slot `acceptOnCommandLine`: main's plan state is attached (command `snapshot.read`); `studio proposals
  accept <id> --base <head> --dry-run` exits 0 with no conflict; the written `studio proposals accept` exits 0; main's
  plan state is detached; (AC-3) `studio proposals list` lists the proposal with state "accepted" and none "staged"
- [X] T005 [US1] Slot `branchMerge`: on a second folder, `studio branch merge --branch main --from <branch>
  --base-revision <head>` exits 0 with no "plan" conflict, one new version, main's plan state detached
- [X] T006 [US1] Slot `acceptInStudio`: on a third folder, MainWindow (offscreen, Options as test_mg4051, workspaceDir set
  to the folder) `promoteCandidateInteractive(<id>, "stage")` returns true; the status line says the candidate was
  accepted; the document's planStatus().state is "detached"
- [X] T007 [US1] Register the three slots in tests/qt/CMakeLists.txt (`backlog.mg4112.ac01_accept_on_command_line`,
  `backlog.mg4112.ac01_branch_merge`, `backlog.mg4112.ac01_accept_in_studio`; RESOURCE_LOCK qt-offscreen, TIMEOUT 300,
  offscreen environment) and link the program with mg_ws_cli, mg_workspace_qt and Qt6::Sql; pass the stock song path as
  a compile definition MG_4112_SONG
- [X] T008 [US1] Change step 4 in src/workspace/selective_merge.cpp: the conflict test compares a key per side ("none"
  without a plan, else the plan component's content hash); the MergeValue values in the conflict stay "<state>:<hash>"

## Phase 4: User Story 2 - A plan that really changed still asks its question (P2)

**Goal**: real plan changes stay conflicts with the one answer keep_current.
**Independent test**: `backlog.mg4112.ac02_plan_conflict_core`.

- [X] T009 [P] [US2] Write tests/core_standalone/mg4112_plan_conflict_check.cpp (Qt-free, MemoryWorkspaceStore,
  DocumentBridge, compilePlan, stageMerge, conflictRows): (a) main plan A, branch detaches A by an edit: no plan conflict;
  (b) branch compiles plan B: one plan conflict, reason plan_not_merged, row options exactly {keep_current}, the sentence
  "Plans are never merged; the target keeps its plan."; committing without answers refused ws.merge.conflicts; (c) main
  compiles plan C after branching and the branch compiles B: the same conflict; (d) main compiles C after branching and
  the branch only detaches A: no plan conflict and the merged version keeps plan C (detached when the music changed);
  prints "mg4112_plan_conflict ac02: OK"
- [X] T010 [US2] Register it in tests/workspace/CMakeLists.txt (`backlog.mg4112.ac02_plan_conflict_core`,
  PASS_REGULAR_EXPRESSION "mg4112_plan_conflict ac02: OK") and add its sorted row to
  tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 5: User Story 3 - The proposal is listed as accepted (P3)

- [X] T011 [US3] Covered by T004's list assertions; read src/cli/studio/studio_proposals.cpp (accept success path) and
  record in research.md which event marks the proposal accepted

## Phase 6: Polish

- [X] T012 Build (with MG-4053 and the lead's other targets: mg_studio_tests, mg_core_tests) and run `^backlog\.mg4112\.`
  plus the neighbours of quickstart.md; apply `slot7-plant-4112.patch`, rebuild, confirm the ac01 slots fail, revert it
- [X] T013 Commit tests and code in scoped commits; no ledger write

## Dependencies

- T001 -> T002 -> US1 (T003-T008); US2 (T009-T010) is independent of US1's tests; US3 (T011) after T004.
- Tests (T003-T006, T009) are written before the code change (T008).

## Parallel opportunities

- T009 (core check) beside T003-T006 (different files); T007 and T010 touch different CMake files.

## Implementation strategy

MVP is US1. US2 guards the rule that plans are never merged. US3 needs no code.

## Phase 7: Convergence

- [X] T014 When the window promotes a candidate and its accepted proposal record cannot be written, tell the person: the document keeps a note (StudioDocument::acceptPromotion) and the window's status after the promotion says the music was accepted but the proposal is still listed as staged and why (src/gui/document.cpp, src/gui/mainwindow.cpp) per FR-005 (partial)
- [X] T015 A studio test on the person's way: a test seam makes the record write fail; the promotion stores the version and the status names the unwritten record (tests/gui/test_mg4112_part_accepted_with_plan.cpp), with a planted fault that drops the note and turns it red per FR-005, FR-007 (missing)
- [X] T016 Build, run `^backlog\.mg4112\.` and core.mg4112_* with full logs in C:/GIT/MidiGenesis-tmp/spec6-logs/slot7/; plant, run, revert per SC-004 (partial)

## Phase 8: User Story 4 - Drafts and plans still arrive after bars were locked (P1, 2026-12-23)

**Goal**: two drafts merge with no plan question whether bars are locked or not, for a song from a plan and one from a
project file; a changed plan is applied beside locked bars.
**Independent test**: `backlog.mg4112.locked_bars_merge_*`, `backlog.mg4112.plan_apply_locked_bars`.

- [X] T017 [P] [US4] Write tests/core_standalone/mg4112_locked_bars_merge_check.cpp (Qt-free): two drafts with the lock made
  never, before and after them, a promotion, two different plans (incoming only, both sides), a draft that changes a locked
  bar; each with a stored plan and with the plan as text; register `backlog.mg4112.locked_bars_merge_core` in
  tests/workspace/CMakeLists.txt with its row in tests/governance/gate_core_step/core-step-dropped-tests.tsv per FR-008, FR-009
  Result 2026-12-23: passes, 19 cases.
- [X] T018 [P] [US4] Write tests/cli/studio/branch/merge_locked_bars.cmake (the real midigenesis_ws) and register six cases
  `backlog.mg4112.locked_bars_merge_<mgl|mgproj>_<never|before|after>` in tests/cli/CMakeLists.txt per SC-005
  Result 2026-12-23: six of six pass.
- [X] T019 [P] [US4] Write tests/cli/studio/plan/plan_apply_locked_bars.cmake and register
  `backlog.mg4112.plan_apply_locked_bars`: applied without `--replace` outside the locked bars, refused inside them with the
  lock named, a hand edit still asks per FR-010, SC-006
  Result 2026-12-23: passes.
- [X] T020 [US4] src/workspace/selective_merge.cpp, step 4: without a stored plan the key is the content hash of the plan read
  from the song's text, or "unread-" and the text's SHA-256 when it cannot be read as a plan per FR-009
  Result 2026-12-23: done; red without it (`carried_plan_ignored`).
- [X] T021 [US4] Planted faults `mg4112-locked-bars-plants.patch` in C:/GIT/MidiGenesis-tmp/spec-handover (`state_counts`,
  `carried_plan_ignored`, `lock_takes_plan_off`, `bars_no_lock`), each red in its tests; sources restored per FR-007
  Result 2026-12-23: five faults, each red in its tests, on cec7062695 (run-plants.log).
- [X] T022 [US4] (`research.r6_e06_dry_run` isn't in the gate; a gate proves only the `backlog.mg4112.*` tests) Run `^backlog\.mg4112\.`, `research.r6_e06_dry_run` (7 of 7) and the neighbours of quickstart.md with current
  programs; logs in C:/GIT/MidiGenesis-tmp/slot1-lockplan/
  Result 2026-12-23: on 05843cc372: 82 of 82 tests with current programs, research.r6_e06_dry_run 7 of 7 (run-clean.log); 11 window tests not run,
  their programs were not built.
- [X] T023 [US4] Say in docs/cli/README.md that a merge keeps the target's plan and locks, and that locked bars do not stand in
  the way of `plan apply`
  Result 2026-12-23: done.

## Phase 9: Convergence

- [X] T024 [US4] src/workspace/merge_conflicts.cpp: a song that has its plan only as text keeps it when merge questions are
  answered (the answered version starts from the current one and gets the plan text again); the case "carried draft with
  another plan" of tests/core_standalone/mg4112_locked_bars_merge_check.cpp and the planted fault `plan_lost_after_answer`
  per FR-008, US4/AC4 (contradicts)
  Result 2026-12-23: passes; red without it (`plan_lost_after_answer`).
- [X] T025 [US4] tests/core_standalone/mg4112_locked_bars_merge_check.cpp: a lock that only the draft has is named and not
  taken over; plan text that cannot be read gives no question when both sides have the same and one when they differ per
  spec Edge Cases, FR-009 (partial)
  Result 2026-12-23: both cases pass.

## Phase 10: After the outside read of 2026-12-30

- [x] T026 [US3] tests/gui/test_mg4888_rejected_everywhere.cpp, `acceptedWhenPromoted`: a proposal promoted through
  `studio branch promote`, `midigenesis_ws promote --apply` and song.promote is listed as accepted with the version that took
  it, per FR-005. Planted fault: the list reads only the stored accepted records (src/cli/studio/studio_proposals.cpp) (Decision 494, 2026-12-31: not a risk area; the hand run was not made, the ordinary test `test_mg4888_rejected_everywhere` is enough.)
- [x] T027 [US2] src/mcp/tools/song_workspace_tools.cpp: a refused song.merge or song.promote names its causes in its text, per
  FR-011; tests/core_standalone/r6_mcp_promote_merge_check.cpp (`checkConflicts`, `checkPromoteConflict`). Planted fault: the text keeps
  only the code and the message (planted-4112-refusal-names-no-cause.patch in C:/GIT/MidiGenesis-tmp/spec-handover, not run) (Decision 494, 2026-12-31: not a risk area; the hand run was not made, the ordinary test `mcp.r6_promote_merge` is enough.)
