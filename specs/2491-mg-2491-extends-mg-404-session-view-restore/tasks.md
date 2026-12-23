# Tasks: Session view restore keeps the selection, the saved viewport and the music (MG-2491)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/view-session.md

**Test regex**: `^backlog\.r8_218\.` (new) plus the rerun `^core\.shell_view_session$`

**Start**: the ledger marks MG-2491 owner-start; implement only after the owner's start.

## Phase 1: Setup

- [ ] T001 Read include/midigenesis/shell/view_session.h, src/shell/view_session.cpp (encode ~35-47, reconcile ~99-117) and tests/core_standalone/shell_view_session_check.cpp to keep the existing behaviour and test intact

## Phase 2: Foundational

- [ ] T002 Create tests/core_standalone/view_session_restore_check.cpp taking a case argument (ac01..ac04), each printing "view_session_restore_check <case>: OK"; register four tests in tests/shell.cmake after `core.shell_view_session` (~125): `backlog.r8_218.ac01_restore_selection`, `backlog.r8_218.ac02_saved_viewport_wins`, `backlog.r8_218.ac03_fallback_view_only`, `backlog.r8_218.ac04_resize_and_hide_guard`, each with its PASS_REGULAR_EXPRESSION

## Phase 3: User Story 1 - Selection comes back (P1)

- [ ] T003 [US1] Add `selectedNotes` to `ViewSession` (sorted unique, "<= 256, ids non-zero"); encode key "selected" after "active" only when non-empty; decode it when present (missing = empty); more than 256 → shell.view.too_large, id 0 → shell.view.out_of_range, in src/shell/view_session.cpp
- [ ] T004 [US1] Add the three-argument `reconcileViewSession(v, trackIds, noteIds)` (drops unknown notes, counts them, then the track reconcile and hide guard); keep the two-argument overload unchanged
- [ ] T005 [US1] Case ac01: 5 stored notes restore; 2 deleted → 3 remain, 2 dropped; the MG-404 encoding of a view without selection is byte-identical to before (compare with a literal from the existing check) and decodes field-for-field equal; 257 selected notes → shell.view.too_large on encode and decode; planted reconcile that ignores the selection must fail the assertions (SC-001, Edge Cases)

## Phase 4: User Story 2 - Saved viewport wins (P1)

- [ ] T006 [US2] Add `OpeningViewport` and `openingViewport(stored)`: Saved when the text decodes, FitSong for none or any decode error
- [ ] T007 [US2] Case ac02: 2 readable views → Saved; no view and a malformed view → FitSong; planted decision returning FitSong for a readable view is rejected (SC-002)

## Phase 5: User Story 3 - Restore never touches the music (P1)

- [ ] T008 [US3] Add `RestoredView` and `readViewForBranch(service, branchId)` reading `viewPreference(viewScopeForBranch(branchId), kViewSessionKey)` only (codes "", "missing" or the decode error); if a layering check refuses the include, place it in src/workspace/view_session_read.cpp per plan
- [ ] T009 [US3] Case ac03 on a MemoryWorkspaceStore workspace with 3 versions: restored, missing and malformed views each leave the head token, the active branch id, every branch head, the version count and the decision count unchanged (FR-004 "selected version"); planted restore that commits a version is caught (SC-003)

## Phase 6: User Story 4 - Resize and hide guard (P2)

- [ ] T010 [US4] Add `clampViewSession(v, lengthTicks, rows, viewportW, viewportH)`: scrollX into [0, max(0, lengthTicks*zoomNum/zoomDen - viewportW)], scrollY into [0, max(0, rows*rowHeight - viewportH)]; zoom and row height unchanged
- [ ] T011 [US4] Case ac04: scroll past the end is clamped; a viewport larger than the content clamps to 0; hiding 4 of 4 tracks restores with none hidden and 4 dropped; no tracks → guard not applied; planted reconcile without the guard is rejected (SC-004, SC-005)

## Phase 7: Polish

- [ ] T012 Re-configure (new test source); build mg_core_tests through the build token; run `^backlog\.r8_218\.` and `^core\.shell_view_session$`

## Split MG-2491-gui (studio window slot, not in this feature)

- src/gui/studio_shell.cpp `captureViewSession` (~2271) stores the selected note ids; `applyViewSession` (~2293) selects them after the three-argument reconcile, uses `openingViewport` before calling `fitSong()`, calls `clampViewSession` on resize; the restore path (~2395) uses `readViewForBranch`.

## Dependencies

T001 → T002 → US1 (T003-T005) → US2 (T006-T007) → US3 (T008-T009) → US4 (T010-T011) → T012. All core edits share view_session.cpp, so they are serial.
