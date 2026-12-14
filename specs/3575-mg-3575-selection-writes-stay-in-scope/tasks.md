# Tasks: Extension and Regenerate selection write only their selection (MG-3575)

**Input**: spec.md, plan.md, data-model.md, contracts/selection-proposal.md
**Tests**: written and compiled, not run (BUILD-1000); running them is deferred to the final test run.

## Phase 1: Setup

- [X] T001 Create the header include/midigenesis/generators/scoped_write.h with `SelectionProposal` (fields as data-model.md: proposal, readStartBar, readEndBar, added, removed, leftOutProtected) and the three functions of contracts/selection-proposal.md

## Phase 2: Foundational

- [X] T002 Implement a local protection probe (locked sections plus notes-kind region locks covering the track, from core/region_locks.h) and the counting of added and removed notes in src/generators/scoped_write.cpp

## Phase 3: User Story 1 - Regenerate part of a bar (P1)

**Independent test**: half-bar selection; the proposal changes only onsets inside it; the song is unchanged until accept.

- [X] T003 [US1] Implement `proposeSelectionRegeneration` in src/generators/scoped_write.cpp: whole bars regenerated on a copy, only new notes with an onset in [start, end) kept through `resolveFreshNotes`, checked with `makeScopedProposal` (scope: one track, the exact ticks)
- [X] T004 [US1] Implement `selectionProposalText` in src/generators/scoped_write.cpp: track, selection as bar.beat from 1, bars read, added, removed, left out
- [X] T005 [US1] Replace the direct write in `MainWindow::regenerateSelection` with a pending proposal; add `acceptSelectionProposal`, `discardSelectionProposal`, `selectionProposalText` and the status-bar buttons `acceptSelectionProposal`, `discardSelectionProposal` in src/gui/mainwindow.h and src/gui/mainwindow.cpp
- [X] T006 [P] [US1] Write the regeneration cases of tests/core_standalone/selection_scope_check.cpp (half bar, bar-aligned equals whole bars, locked note kept, crossing note kept, planted spill refused) and register `core.selection_scope` in tests/generators/CMakeLists.txt (written, not run; run deferred to the final test run)

## Phase 4: User Story 2 - An extension adds, it does not erase (P1)

**Independent test**: existing notes in the selection all survive an accepted extension proposal.

- [X] T007 [US2] Implement `proposeExtensionInsert` in src/generators/scoped_write.cpp: every song note kept, extension notes outside the selection dropped, the rest clipped and passed through the collision rule, notes sounding in locked material left out and counted, `extension.empty` when nothing remains
- [X] T008 [US2] Make `MainWindow::generateFromExtension` produce the pending proposal in src/gui/mainwindow.cpp
- [X] T009 [P] [US2] Write the extension cases in tests/core_standalone/selection_scope_check.cpp (all old notes kept, outside note dropped, locked section left out, empty refused) (written, not run; run deferred to the final test run)

## Phase 5: User Story 3 - A stale proposal is refused (P1)

- [X] T010 [US3] In `acceptSelectionProposal` refuse with `selection.stale` when the document token differs from the base token or approve reports `ws.service.stale`; drop the proposal; src/gui/mainwindow.cpp
- [X] T011 [US3] Update tests/gui/test_studio.cpp: Ctrl+R and the extension leave the song unchanged, accept applies, undo restores exactly, a hand edit before accept gives `selection.stale` (written, not run; run deferred to the final test run)

## Phase 6: Polish

- [X] T012 Compile mg_core, mg_core_tests objects and the studio window through the build token (`--target` only); record the compile in the code commit — compiled 2026-12-14 00:02-00:09 EST (build/s6-p-b1.log in the slot; mg_core, selection_scope_core_check, mg_gui, test_studio)
- [X] T013 Second read of the diff against FR-001..FR-009

## Dependencies

T001 -> T002 -> T003/T007 -> T005/T008 -> T010. T006, T009, T011 can be written beside the code once T001 exists.

## Implementation strategy

US1 first (the Ctrl+R path), then US2, then the stale refusal; one compile for the whole group of features (BUILD-1000 rule 13).
