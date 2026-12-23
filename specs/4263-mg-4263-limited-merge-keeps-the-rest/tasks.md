# Tasks: A merge limited to a track or bars keeps the rest of the draft mergeable (MG-4263)

**Input**: specs/4263-mg-4263-limited-merge-keeps-the-rest/ (spec.md, plan.md, research.md, data-model.md,
contracts/merge-rest.md, quickstart.md)

**Tests**: requested (lead, 2026-12-23): tests first, each with its planted fault, on the person's way (command line and
window). Task boxes stay open until a build has shown the task met.

**Test regex**: `^(backlog\.mg4263\..*|core\.mg4263\..*|core\.r6_studio_branch|gui\.merge\..*|backlog\.mg4159\..*)$` plus the
storage budget and selective acceptance checks named in T021 and T016.

## Phase 1: Setup

- [ ] T001 Bind MG-4263 with `mg_ledger bind` once batch Q's gate has recorded it (lead, 2026-12-23)

## Phase 2: Foundational (tests first)

- [ ] T002 Write tests/cli/studio/branch/merge_rest.cmake with helpers (import a song without a plan, draft `idea`, commit
  a note change on track 1, on track 2 and in bars 5-6, a chord, a section energy and a setting; merge with scope; read
  taken, left_out, rest, partial, earlier_partial, unclear, decided_earlier); register backlog.mg4263.ac01..ac06 in
  tests/cli/CMakeLists.txt (needs midigenesis_ws)
- [ ] T003 Write tests/core_standalone/merge_rest_check.cpp (Qt-free) with a fixture that writes an old-style full-parent limited
  merge through DocumentBridge::merge (the older program's record) and the new record; register core.mg4263.merge_rest

## Phase 3: User Story 1 - The rest of a draft can still be merged (P1)

**Independent test**: backlog.mg4263.ac01, backlog.mg4263.ac01_window

- [ ] T004 [US1] ac01: `--track 1` then a full merge takes the track 2 note, the chord, the section energy and the setting
  and nothing of track 1; `--bars 1-2` then a full merge takes bars 5-6; a newer draft version after a limited merge
  brings both; a draft merged completely is refused `ws.merge.nothing` (AC-1, AC-3). Planted: today's parent rule (the
  old-style record) loses the rest
- [ ] T005 [US1] Window case `limitedThenWhole` in tests/gui/test_studio_merge.cpp ("Active track only" then the whole
  song); register backlog.mg4263.ac01_window in tests/qt/CMakeLists.txt
- [ ] T006 [US1] D1 in src/workspace/selective_merge.cpp stageMerge: stage again without the scope; StagedMerge::rest in
  include/midigenesis/workspace/selective_merge.h (every kind the merge knows)
- [ ] T007 [US1] (same commit as T022, lead 2026-12-23: no state in between may lose a draft) D2: DocumentBridge::partialMerge in src/workspace/document_bridge.cpp (one parent, scope
  `partial-merge <draft version> <scope>`); commitMerge (src/workspace/selective_merge.cpp:1071) uses it when the rest is
  not empty and records the draft version in merge.numbers (as rememberCandidate, src/orchestration/selective_acceptance.cpp:64)
- [ ] T008 [US1] commitPromotion (src/workspace/candidate_promotion.cpp:71) with a limited scope and a rest: same rule

## Phase 4: User Story 2 - The first merge names what stays in the draft (P1)

**Independent test**: backlog.mg4263.ac02, backlog.mg4263.ac04

- [ ] T009 [US2] ac02: `--track 1` preview and apply list every track 2 note (`note:<id>`, `outside_scope`), the chord,
  section and setting, and the `rest` summary; `partial: true`. Planted: an empty list fails
- [ ] T010 [US2] ac04: `--track 99` and `--bars 90-95` refused naming the missing track or bars (`ws.merge.scope`, exit 2 as mapped today);
  a `--bars 3-3` merge that takes nothing names the notes outside the scope in its `ws.merge.nothing_taken` message and
  never "it has no change for this target" (FR-014). Planted: today's message
- [ ] T011 [US2] src/workspace/selective_merge.cpp names each note change outside the scope; src/workspace/merge_action.cpp
  (:201-210) the reply fields `partial`, `rest`, the scope check (D7) and the corrected nothing_taken message; exit mapping
  in src/cli/studio/studio_core.cpp
- [ ] T012 [US2] Window status names the rest (src/gui/merge_dialog.cpp; extends T005's case)

## Phase 5: User Story 3 - What the person decided stays decided (P1)

**Independent test**: backlog.mg4263.ac03

- [ ] T013 [US3] ac03: a conflict answered keep_current in a `--track 1` merge is not asked by the full merge
  (decided_earlier, main keeps its value); after the draft changes it again, it is asked. Planted: a decided item asked
  again (merge.decided ignored)
- [ ] T014 [US3] merge.decided in src/workspace/merge_numbers.cpp and include/midigenesis/workspace/merge_numbers.h:
  `{"<draft version>": {"<item key>": "<sha256 of the item's stored form>"}}`, "only version, item key and hash", bounded
  with kMaxRememberedNumbers; written by commitMerge for each conflict kept in a partial merge
- [ ] T015 [US3] stageMerge reads merge.decided of versions that are ancestors of the incoming one (equal hash: keep the
  target's value, list decided_earlier)
- [ ] T016 [US3] Limited promotion (src/workspace/candidate_promotion.cpp, through rememberDecided in
  src/workspace/selective_merge.cpp) writes merge.decided for kept conflicts. Partial acceptance
  (src/orchestration/selective_acceptance.cpp) refuses every conflict, so it has no answer to write (D20): the test
  checkPromotionRemembers (tests/core_standalone/merge_rest_check.cpp) proves the refusal and that earlier answers stay

## Phase 6: User Story 4 - Workspaces with an earlier limited merge get their rest back (P2)

**Independent test**: core.mg4263.merge_rest, backlog.mg4263.ac05, backlog.mg4263.ac05_window

- [ ] T017 [US4] Cases in tests/core_standalone/merge_rest_check.cpp: old-style record → earlier_partial lists each left-out item
  (with the merge's version) before writing and the apply takes it; an item changed on main since is a conflict; a merged
  value equal to neither side is `unclear` and a conflict; a chain (track 1 old-style, bars new-style, then a newer draft)
  ends with every change once and none twice. Planted: the older-workspace check switched off loses the rest
- [ ] T018 [US4] ac05 through the real program on a workspace with the old-style record: preview names earlier_partial,
  apply takes it
- [ ] T019 [US4] D4 in src/workspace/selective_merge.cpp stageMerge: find the full-parent non-partial merge M whose merge
  parent is the common version; classify (rest, decided, unclear); stage on base0; write nothing
- [ ] T020 [US4] Window: earlier_partial rows with "leave out" recorded as decided (FR-008), src/gui/merge_dialog.cpp;
  case in tests/gui/test_studio_merge.cpp registered backlog.mg4263.ac05_window

## Phase 7: User Story 5 - A draft with something left over never looks fully merged (P2)

**Independent test**: the storage budget check, backlog.mg4263.ac06

- [ ] T021 [US5] Cleanup case in the storage budget check (tests/core_standalone/workspace_storage_budget_check.cpp): an assistant draft taken in part with a rest
  is not eligible, reason `rest_not_merged`; also for an old-style record. Planted: a cleanup that ignores the rest
  offers it
- [ ] T022 [US5] D8 in src/workspace/storage_budget.cpp evaluate (:122-163): reason `rest_not_merged`; a removal on purpose
  names the left-over changes and needs its own confirmation (src/workspace/service.cpp:1602)
- [ ] T023 [US5] ac06 (tests/cli/studio/branch/merge_rest.cmake): the history shows the partial merge's scope
  `partial-merge ...` and one parent, and the cleanup never lists a person's draft; the cleanup preview with
  `rest_not_merged` runs in storageCleanup (tests/cli/studio/branch/studio_branch_core_check.cpp, core.r6_studio_branch),
  because only an assistant's draft is a cleanup candidate

## Phase 8: Polish & Cross-Cutting

- [ ] T024 D5: src/workspace/plan_bridge.cpp withoutLocks leaves merge.numbers and merge.decided out (lead ruling
  2026-12-23); checkMergeMemoryKeepsAttached in tests/core_standalone/workspace_plan_bridge_check.cpp [planted: the keys
  kept in the comparison -> detached]
- [ ] T025 D6: merge.decided left out of exported project files; test an exported .mgproj; add merge.decided to MG-4159's
  non-settings list (src/workspace/selective_merge.cpp:860)
- [ ] T029 FR-011: a case in tests/core_standalone/merge_rest_check.cpp (checkPlainRecord) that a new-style partial merge needs no new table or
  schema version (one parent, plain metadata) and opens and merges with the store code of 2545c2dbc6 unchanged
- [ ] T026 Locks: a rest item in a locked part is refused as in any merge (case in merge_rest_check.cpp)
- [ ] T027 Regenerate command-catalog.md, cli-reference.md (tests/resources/generated/reference/cli/) and interface-index.json
  if help or reply fields change; one sentence in docs/cli/README.md
- [ ] T028 After batch Q's gate: build `midigenesis_ws mg_core_tests mg_studio_tests` (build token, SLOTS=5, -j 5), run the
  test regex, fill plan Results, delete RESUME.md

## Phase 9: Reader C's faults (2026-12-23; red test first, commit per fault)

- [ ] T030 [US1] Fault 1 (lead rule, D9): parts an earlier partial merge took have the draft's value at that merge as the
  base (src/workspace/selective_merge.cpp, stageMerge, from the record's stored scope via parsePartialRecord); only the
  items that merge applied move; test checkTakenStaysTaken in tests/core_standalone/merge_rest_check.cpp (set back, taken
  new note deleted, third value, draft changes it again with main unchanged and changed)
- [ ] T031 [US4] Fault 1 in older workspaces: the common version is the draft at the newest old merge with rest and unclear
  items at their earlier value (olderPartial in src/workspace/selective_merge.cpp); the older-workspace block of
  checkTakenStaysTaken
- [ ] T032 [US4] Fault 2 (D10): olderPartial reads every older full-parent merge, oldest first, and keeps an older rest;
  test checkOldChain
- [ ] T033 [US4] Fault 3 (D11): the comparisons use the numbers M remembers for N and name items in the draft's numbering;
  test checkOldNewNotes
- [ ] T034 [US3] Fault 4 (D12): a removed item's fingerprint is `absent` (mergeValueFingerprint); test checkRemovedKept
- [ ] T035 [US5] Fault 5 (D13): the whole-song comparison is filtered by the same earlier decisions as the questions; a
  complete merge drops the draft's merge.decided entries; test checkDecidedOnlyLeft
- [ ] T036 [US3] Fault 6 (D14): commitPromotion writes merge.decided (rememberDecided); test checkPromotionRemembers
- [ ] T037 Smaller points: decided items named as {item, version} (also when quiet now); earlier_partial lists only what
  this merge takes; an unclear item is asked also when main holds the common value; reply `rest` grouped by track and
  bars (src/workspace/merge_action.cpp); a locked item's only answer is not stored (src/workspace/merge_conflicts.cpp);
  covered by checkDecidedStays, checkRemovedKept and the CLI cases in tests/cli/studio/branch/merge_rest.cmake

## Dependencies

T002-T003 → each story's tests → its code. US1 (T006-T007) before US2's fields, US3 and US4; US5 needs T007.
Parallel: window tasks T005, T012, T020 are sequential (one file); T014 and T022 can overlap; the cases in merge_rest.cmake
are sequential.

## Strategy

MVP: US1 + US2. Then US3, US5 (small and important: the cleanup), US4. Each story is checked by its own test with its
planted fault.

## Phase 10: Convergence

Assessed on paper at 9c2e77b685 (2026-12-23; builds held by the lead). Evidence: 155/155 targeted tests green at
f7bb5c324d (scratch log mg4263_test5.log); plants 10 of 11 run from patches (f3 and f6 still to run). "met" means met by
the named code and a test that ran green; nothing here ticks a box.

| Item | Met by (file or test) | Gap |
|---|---|---|
| FR-001 | selective_merge.cpp stageMerge whole-song comparison and commitMerge partialMerge; backlog.mg4263.ac01, ac02; core.workspace_storage_budget_standalone (checkPartialMergeKeepsDraft) | none |
| FR-002 | stageMerge taken-parts base (D9), olderPartial (D10, D11); checkTakenStaysTaken, checkRestBack, checkOldChain, checkOldNewNotes; ac01 | none |
| FR-003 | stageMerge rest filtered by decisions (D13); checkDecidedOnlyLeft | none |
| FR-004 | leftOut outside_scope, reply `rest` (merge_action.cpp), merge_dialog.cpp status; ac01, ac02, backlog.mg4263.ac01_window | partial: no test reads the reply's `rest` summary |
| FR-005 | merge_action.cpp ws.merge.scope before staging; ac04 | none |
| FR-014 | nothing_taken names outside_scope; ac04 (`--bars 3-3`) | none |
| FR-006 | merge.decided (rememberDecided), fingerprint incl. `absent`; checkDecidedStays, checkRemovedKept, checkPromotionRemembers | partial: partial acceptance (selective_acceptance.cpp) writes none (T016) |
| FR-007 | olderPartial rest, decided, unclear (asked); checkRestBack, checkChangedSinceIsAsked, checkUnclearIsAsked | partial: no CLI case on a real old-style workspace (T018) |
| FR-008 | none | missing: window leave-again = decided (T020) |
| FR-009 | one parent keeps the draft ahead (research.md point 6) | partial: no test for delete/archive or ahead/behind after a partial merge |
| FR-010 | locks unchanged in mergeEnvelopes | missing: the locks case (T026) |
| FR-011 | plain metadata, one parent, no new format | missing: the case with the old store code (T029) |
| FR-012 | plan stays attached: checkMergeMemoryKeepsAttached; settings exclusion | missing: merge.decided left out of exported files (T025) |
| FR-013 | storage_budget.cpp rest_not_merged for partial-merge records; checkPartialMergeKeepsDraft | partial: an older full-parent limited merge is not protected; a later complete merge does not clear the reason; the separate yes for a deliberate removal is not built |
| SC-001 | ac01 | none |
| SC-002 | checkOldChain (old + old) | partial: no chain with old and new records mixed |
| SC-003 | ac01, ac02 left names | none |
| SC-004 | checkDecidedStays (0, then 1 after a change) | none |
| SC-005 | checkRestBack, checkOldChain, checkOldNewNotes | none |
| SC-006 | as FR-009 | partial (FR-009) |
| SC-007 | plants: parent rule, empty names, older check off, decided asked again, cleanup ignores rest all red | partial: f3 and f6 plants not run yet |
| SC-008 | checkPartialMergeKeepsDraft | partial (FR-013) |
| US1/AC1 | ac01 | none |
| US1/AC2 | ac01 bars mode | none |
| US1/AC3 | backlog.mg4263.ac01_window | none |
| US1/AC4 | checkTakenStaysTaken (draft changes A again) | none |
| US1/AC5 | ac01 (all inside: refused as nothing) | none |
| US1/AC6 | checkTakenStaysTaken | none |
| US2/AC1 | ac02 | none |
| US2/AC2 | backlog.mg4263.ac01_window | none |
| US2/AC3 | ac04 | none |
| US3/AC1 | checkDecidedStays | none |
| US3/AC2 | checkDecidedStays (72) | none |
| US4/AC1 | checkRestBack | partial: CLI on a real old-style workspace (T018) |
| US4/AC2 | checkChangedSinceIsAsked | none |
| US4/AC3 | checkUnclearIsAsked | none |
| US4/AC4 | none | missing (T020) |
| US5/AC1 | design (one parent) | partial: no test |
| US5/AC2 | design | partial: no test |
| US5/AC3 | checkPartialMergeKeepsDraft | partial: CLI preview (T023) |

- [ ] T038 Protect the rest of an older full-parent limited merge in the cleanup (olderPartial's rest for each draft version) in src/workspace/storage_budget.cpp, with a case in tests/core_standalone/workspace_storage_budget_check.cpp, per FR-013 (partial)
- [ ] T039 Clear rest_not_merged once a later complete merge of the draft holds every change (src/workspace/storage_budget.cpp), case in workspace_storage_budget_check.cpp, per FR-013 (partial)
- [ ] T040 A deliberate removal of a draft with a rest names what would be lost and needs a separate yes (src/workspace/storage_budget.cpp and its CLI and window callers), per FR-013 (missing)
- [ ] T041 A test that reads the reply's `rest` summary (track, bars, changes) in tests/cli/studio/branch/merge_rest.cmake ac02, per FR-004 (partial)
- [ ] T042 A chain with old and new records mixed (old track merge, new bars merge, newer draft) in tests/core_standalone/merge_rest_check.cpp, per SC-002 (partial)
- [ ] T043 Tests for branch list ahead/behind and delete/archive after a partial merge (tests/cli/studio/branch/merge_rest.cmake), per FR-009 and US5/AC1-AC2 (partial)
- [ ] T044 Run the f3 (numbers) and f6 (promotion forgets) plants from patches, per SC-007 (partial)
- [ ] T045 A merge of the song back into its draft after an older program's limited merge keeps the draft's left-over changes (D18, src/workspace/selective_merge.cpp); tests checkMainIntoDraftKeepsRest and checkLaterBranchNotAsked in tests/core_standalone/merge_rest_check.cpp, per FR-015 (missing)
- [ ] T046 An undone limited merge counts nothing as taken (D19, src/workspace/selective_merge.cpp); test checkUndoneMergeBringsAll in tests/core_standalone/merge_rest_check.cpp, per FR-015 (missing)

## Phase 11: Convergence

Assessed by reading at f71afb1db9 (2026-12-23). Phase 10's table is the state before T016 to T046; this one replaces it.
"written" means: the code and its test exist and were read against the item, but they have never been compiled or run, so
the item is not met yet. "ran" means the test was green at f7bb5c324d; the code changed since, so it has to run again.

| Item | Met by (file or test) | State | Gap |
|---|---|---|---|
| FR-001 | stageMerge whole-song comparison, partialMerge; backlog.mg4263.ac01, ac02 | ran | none |
| FR-002 | taken-parts base (D9), olderPartial (D10, D11); checkTakenStaysTaken, checkRestBack, checkOldChain, checkOldNewNotes, checkMixedChain | ran; checkMixedChain written | none |
| FR-003 | rest filtered by decisions (D13); checkDecidedOnlyLeft | ran | none |
| FR-004 | left_out, reply `rest`, window status; ac01, ac02 (`rest` read), backlog.mg4263.ac01_window | ran; `rest` check written | none |
| FR-005 | ws.merge.scope before staging; ac04 | ran | none |
| FR-006 | merge.decided; checkDecidedStays, checkRemovedKept, checkPromotionRemembers; ac06 (answered note) | ran; ac06 written | none (partial acceptance has no answer, D20) |
| FR-007 | olderPartial; checkRestBack, checkChangedSinceIsAsked, checkUnclearIsAsked; ac05 through the program | ran; ac05 written | none |
| FR-008 | askLeftBehind, afterOlderMerge, leaveDecided (D17); checkLeftAgainIsDecided, backlog.mg4263.ac05_window | written | none |
| FR-009 | one parent; ac06 (history, branch list, preview); storageCleanup | written | none: the product has no ahead/behind figure and no archive or delete command besides the cleanup |
| FR-010 | mergeEnvelopes locks; checkLockedRest | written | none |
| FR-011 | plain metadata, one parent; checkPlainRecord; store files unchanged since 2545c2dbc6 | written | none |
| FR-012 | sameMusic (checkMergeMemoryKeepsAttached), projectTextWith and composition.json (D21); checkDecidedStays, ac06 | ran; export written | none |
| FR-013 | leftOverOf, ws.cleanup.left_over (D15, D16); checkPartialMergeKeepsDraft, checkOlderDraftKept, checkRestCleared, checkUnreadableKept, checkRemovalNeedsItsOwnYes, storageCleanup, backlog.mg4263.ac06_window | written | time of the cleanup list not measured (T048) |
| FR-014 | nothing_taken names the rest; ac04 | ran | none |
| FR-015 | D18, D19; checkMainIntoDraftKeepsRest, checkLaterBranchNotAsked, checkUndoneMergeBringsAll | written; partial | an undone limited merge of an OLDER program: the parts it took are not brought back and not named (T049) |
| SC-001, SC-003, SC-004, SC-005 | ac01, ac02, checkDecidedStays, checkRestBack, checkOldChain | ran | none |
| SC-002 | checkOldChain, checkMixedChain | written | none |
| SC-006, SC-008 | as FR-009 and FR-013 | written | none |
| SC-007 | 10 faults caught before; f3 and f6 not run | partial | the new tests' faults are not run (T044, T047) |
| US1/AC1-AC6, US2/AC1-AC3, US3/AC1-AC2 | the tests of Phase 10's table (T013's ac03 is checkDecidedStays; no backlog.mg4263.ac03 is registered) | ran | none |
| US4/AC1 | checkRestBack, ac05 | ac05 written | none |
| US4/AC2, US4/AC3 | checkChangedSinceIsAsked, checkUnclearIsAsked | ran | none |
| US4/AC4 | backlog.mg4263.ac05_window | written | none |
| US5/AC1 | ac06 (history, branch list) | written | none |
| US5/AC2 | cleanup only (no other delete or archive exists); storageCleanup, backlog.mg4263.ac06_window | written | none |
| US5/AC3 | checkPartialMergeKeepsDraft, checkOlderDraftKept, storageCleanup | written | none |
| Public pages | docs/cli/README.md, docs/guides/professional.md | written | generated references wait for the build (T027) |

- [ ] T047 Run the planted faults of the new tests in one build (older draft removable, reason never clears, unreadable ignored, no second yes, main into draft, undo still counts, left again returns, older record forgets, export keeps answers, no summary), each red in its test, per SC-007 (partial)
- [ ] T048 Time the cleanup list on a song with many drafts taken in part (src/workspace/storage_budget.cpp leftOverOf stages each one), per plan: D15 (partial)

T049 (what a later merge does after an older program's limited merge was undone) is MG-4371 and no task here (FR-015).

## Phase 12: One record per limited merge (second independent reader, 2026-12-23; plan D22 to D25)

These replace the storage described in T014, T015, T030, T034, T035, T036 and T046; their tests stay.

- [ ] T050 The record and the common version of an item: include/midigenesis/workspace/merge_record.h and
  src/workspace/merge_record.cpp (D22); used by stageMerge in src/workspace/selective_merge.cpp in both directions
- [ ] T051 [US3] Every answer is settled (keep current, take incoming, take base, a typed value), except a question with
  "keep current" as its only answer: src/workspace/merge_conflicts.cpp; test checkEveryAnswerStays in
  tests/core_standalone/merge_rest_check.cpp, per FR-006
- [ ] T052 [US1] Two limited merges of one draft version, the second undone: its track comes again, the first one's does not;
  the cleanup keeps the draft: checkSecondMergeUndone (merge_rest_check.cpp), checkUndoneMergeKeepsDraft
  (tests/core_standalone/workspace_storage_budget_check.cpp), backlog.mg4263.ac07 and backlog.mg4263.ac07_window, per FR-015
- [ ] T053 [US1] A later change on main stands after main, draft, whole merge: checkSetBackThroughTheDraft, per FR-002
- [ ] T054 [US1] Tracks and notes are recorded by the draft's numbers: checkTrackWithTwoNumbers, per FR-002
- [ ] T055 [US1] A finished merge is not offered again, for each answer and with a changed lock: checkFinishedIsFinished and
  backlog.mg4263.ac07, per FR-003
- [ ] T056 [US4] A limited merge without a record is worked out again, an unreadable one is named (D23):
  checkMergeWithoutRecord, per FR-016
- [ ] T057 [US2] The window names tracks and bars instead of note numbers (D24): src/gui/merge_dialog.cpp, case
  limitedThenWhole in tests/gui/test_studio_merge.cpp, per FR-004
- [ ] T058 Made-up songs with fixed seeds (D25): tests/core_standalone/merge_rest_property_check.cpp, registered
  core.mg4263.merge_property, per SC-009; its time goes to quickstart.md
- [ ] T059 Public pages: docs/cli/README.md and docs/guides/professional.md say what a later merge brings after a limited one, what an
  undo does, and what is left to MG-4371
- [ ] T060 Planted faults: C:/GIT/MidiGenesis-tmp/spec-handover/mg4263-plants.patch (27 faults, one build), each red in its test; which old
  fault a new one replaces is in the head of its run script, per SC-007
- [ ] T061 Merge with integ/round3-small: merge memory, fitted words and locked bars all leave the plan attached
  (src/workspace/plan_bridge.cpp, tests/core_standalone/workspace_plan_bridge_check.cpp)

## Phase 13: Convergence

Findings of the third independent reader (2026-12-23).

- [ ] T062 [US1] What only a lock keeps out of a merge stays in the draft, is named, and comes after unlocking; also when the whole draft
  was merged, when the record is lost, and after a merge by an older program: src/workspace/selective_merge.cpp,
  src/workspace/merge_conflicts.cpp, src/workspace/merge_record.cpp; test checkLockedInWholeMerge in
  tests/core_standalone/merge_rest_check.cpp, per FR-010 (contradicts)
- [ ] T063 [US2] A whole track that an earlier merge left behind has no row; the window says that it is taken as a whole:
  src/gui/merge_dialog.cpp, per FR-008 (partial)
- [ ] T064 [US4] A limited merge without a record whose version cannot be read is named as unclear: checkMergeWithoutRecord, per FR-016 (partial)
- [ ] T065 The made-up songs are stopped after 60 seconds: tests/workspace_alternatives.cmake, per SC-009 (partial)
- [ ] T066 contracts/merge-rest.md uses the program's own sentences for a missing track and missing bars, per FR-005 (contradicts)
- [ ] T067 Planted faults for T062 and for three older ways: the patch of T060 then holds 29 faults instead of 27, per SC-007 (missing)
