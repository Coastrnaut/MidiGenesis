# Tasks: Recovery listing, explicit last branch, one-move section history, reported dropped notes (MG-1643)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/recovery-and-history.md
**Feature test regex**: `^backlog\.cap_0231\.ac0[1-4]_` (tests `backlog.cap_0231.ac01_recovery_listing`,
`backlog.cap_0231.ac02_last_branch_explicit`, `backlog.cap_0231.ac03_section_move_one_change`,
`backlog.cap_0231.ac04_replace_region_reports_dropped`). Reruns:
`^core\.workspace_history_search_standalone$|^test_mgl_transaction$|^test_workspace_restore$`.
**Planted faults** (each must fail its test): (a) listing skips versions missing from the copy → ac01; (b) the copy
listed in place of the original → ac01; (c) reopen ignores the record and opens main silently → ac02; (d) reopen
approves the pending candidate → ac02; (e) move detection off → history lists note changes (ac03); (f) a pitch change
in the moved section hidden by the grouping → ac03; (g) the clash skip not recorded → ac04.
**Split** (withdrawn 2026-12-23, reader aa4d: one id builds all; MG-1642b below means MG-1642, MG-1643b means MG-1643; was): MG-1643 = T004-T007 (AC-3, AC-4); MG-1643b = T002-T003 (AC-1, AC-2, after MG-1642b);
MG-1643-gui (studio window slot), which also calls `recordLastBranch` when the person switches branches. **Song kinds**: AC-1..AC-3 workspace songs; AC-4 workspace and classic projects.

## Phase 1: Setup

- [X] T001 (the code written from it builds, g7-build7.log) Re-read `include/midigenesis/workspace/startup_recovery.h`, `branch_switch.h` (`resolveSwitchTarget`),
  `service.h:359-360` (view preferences), `history_search.h:86` (`historyFacts`), `arrange/section_edit.h` (MG-437
  move), `src/mgl/transaction.cpp:105-136` (`replaceRegion`) and MG-1642b `song_origin.h`; no changes.

## Phase 2: User Story 1 - recovery listing (P1)

- [X] T002 [US1] (backlog.cap_0231.ac01_recovery_listing passed offscreen, g7-final-2.log) Create `include/midigenesis/workspace/recovery_listing.h` / `src/workspace/recovery_listing.cpp` with
  `CopyEntry`, `RecoveryListing`, `recoveryListing(...)` exactly as data-model.md ("folder name only, never a full
  path"; "Checks at most `kRecoveryListLimit` (200) siblings"; error `ws.recovery.open`); last verified per research R1.
  Write `tests/workspace_qt/test_recovery_listing.cpp` (real SQLite): song, backup, 3 more versions, restore beside →
  2 entries, copy label names the backup id, openable, exactly the 3 versions missing; damage the newest blob of the
  original → last verified is the version before; a damaged sibling copy → openable false with its code; a sibling with
  another song id → not listed; both databases' SHA-256 unchanged. Register in `tests/workspace_saving.cmake` with
  `mg_add_qtest(mg_qt_tests test_recovery_listing ...)`, link `mg_workspace_qt Qt6::Sql`, and
  `add_test(NAME backlog.cap_0231.ac01_recovery_listing COMMAND mg_qt_tests test_recovery_listing)` with the ENVIRONMENT
  of the `mg_add_qtest` test and TIMEOUT 600.

## Phase 3: User Story 2 - last branch explicit (P1)

- [X] T003 [US2] (backlog.cap_0231.ac02_last_branch_explicit passed, g7-final-2.log) Create `include/midigenesis/workspace/last_branch.h` / `src/workspace/last_branch.cpp`
  (`kLastBranchScope`, `kLastBranchKey`, `recordLastBranch`, `ReopenView`, `reopenBranch`; messages of spec FR-003).
  Write `tests/core_standalone/last_branch_check.cpp` (MemoryWorkspaceStore): draft D with a pending proposal;
  `recordLastBranch(D)`; reopen → D, `lastViewed` true, "Opened on D (last viewed)."; main and D heads unchanged; the
  proposal still `pending`; history size unchanged; archive D → main with the archived message; no record → main with
  the none message. Register in `tests/workspace_alternatives.cmake` as `backlog.cap_0231.ac02_last_branch_explicit`
  (pass text `last_branch_check: OK`, TIMEOUT 300).

## Phase 4: User Story 3 - section move is one change (P2)

- [X] T004 [US3] (built, g7-build7.log; backlog.cap_0231.ac03 passed, g7-final-2.log) Create `include/midigenesis/workspace/section_move_detect.h` / `src/workspace/section_move_detect.cpp`
  (`SectionMove`, `detectSectionMoves`, research R3); in `history_search.h` add `HistoryEntry::sectionMoves` and in
  `src/workspace/history_search.cpp` `historyFacts` fill it and word the summary "Moved section '<label>' from bar <a>
  to bar <b> (<n> notes)" plus the remaining changes; `VersionDiff` untouched.
- [X] T005 [US3] (backlog.cap_0231.ac03_section_move_one_change passed, g7-final-2.log) Write `tests/core_standalone/section_move_history_check.cpp`: 4-section song; move Chorus after Bridge
  with the MG-437 section edit and commit → the entry has 1 move and its summary names no note change; same move plus one
  pitch change → 1 move and 1 note change; a plain shift of notes (no reorder) → `sectionMoves` empty, summary as before;
  two moves → 2; `diffVersions` output equals the output before this feature (same note list). Register in
  `tests/workspace_alternatives.cmake` as `backlog.cap_0231.ac03_section_move_one_change` (pass text
  `section_move_history_check: OK`, TIMEOUT 300).

## Phase 5: User Story 4 - dropped notes reported (P2)

- [X] T006 [US4] (built, g7-build7.log; backlog.cap_0231.ac04 passed, g7-final-3.log) In `include/midigenesis/mgl/transaction.h` add `struct DroppedNote` and `TxReceipt::droppedOverlaps`
  ("operation order; empty in dry runs"); in `src/mgl/transaction.cpp` `replaceRegion` record each skipped clash with
  track, bar, beat (time map), pitch and reason "overlaps a kept note of the same pitch".
- [X] T007 [US4] (backlog.cap_0231.ac04_replace_region_reports_dropped passed, g7-final-3.log) Write `tests/core_standalone/replace_region_dropped_check.cpp` on the fixture
  `tests/fixtures/mgl/transaction/project.mgl`: run one `regenerate_phrase` transaction (fixed seed) on a copy and take
  a note N it wrote (track, start s, pitch p); add a locked note of pitch p starting at s on that track to a fresh copy
  and run the same transaction → `droppedOverlaps` lists exactly N's position (track, bar, beat, pitch p, reason); the
  rest of the score equals the first run's score minus N; a transaction with no clash → empty list; the same transaction
  as a dry run → empty. Register in `tests/core/CMakeLists.txt` as `backlog.cap_0231.ac04_replace_region_reports_dropped`
  (pass text `replace_region_dropped_check: OK`, TIMEOUT 300). The unchanged `test_mgl_transaction` rerun proves the
  music and revisions of existing cases are as before (FR-007).

## Phase 6: Polish

- [X] T008 (built, g7-build7.log; four feature tests passed, g7-final-2/3.log; core.workspace_history_search_standalone, test_mgl_transaction and test_workspace_restore passed, g7-regress.log; plants (a)-(g) each turned a test red, g7-plants.tsv; honesty list covers the programs; governance.interface_index passed, g7-gov.log) Re-configure, build `mg_core_tests` and `mg_qt_tests`, run the feature regex and the reruns; apply planted
  faults (a)-(g) one at a time and confirm each fails; add the honesty-reasons entries
  (`tests/r6/end_user_paths/honesty-reasons.json`) and run `^governance\.(interface_index|r6_test_honesty)$`.

## Dependencies

T001 first. T002 needs MG-1642b (`song_origin.h`). T003, T004-T005 and T006-T007 touch disjoint files except
`tests/workspace_alternatives.cmake` (T003, T005) and `history_search.*` (shared with MG-1642 AC-1: merge whichever
lands second). T008 last.

## Parallel opportunities

T006-T007 [US4] can run beside T003 [US2] and T004-T005 [US3].

## Implementation strategy

MVP is MG-1643 proper (US3 and US4, pure core); MG-1643b (US1, US2) after MG-1642b; then the GUI split.

## Phase 7: Convergence

- [ ] T009 Reach recoveryListing (src/workspace/recovery_listing.cpp:48), recordLastBranch and reopenBranch (src/workspace/last_branch.cpp:11, :20) from a product entry point (studio startup recovery and reopen of MG-1643-gui, or a studio CLI command) with a registered tier_gate test through that entry point, per FR-001..FR-004, SC-001, SC-002 (missing)

## Gate 4c review (2026-12-25)

- T009 open: recoveryListing, recordLastBranch and reopenBranch have no product entry point with a tier_gate test yet (unbuilt work).
