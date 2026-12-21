# Tasks: Insert a drum fill before the selected section (MG-3834)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md),
[contracts/section-fill.md](contracts/section-fill.md)

**Tests**: requested by the ledger acceptance (`gui.insert_fill_preview_keep_undo`).

## Phase 1: Setup

- [ ] T001 Confirm the reuse points (read only): `edit::regenerateRegion` in include/midigenesis/generators/edit.h, `tl::songFingerprint` in include/midigenesis/timeline/hierarchy.h, `setProposalPreview` in src/gui/pianoroll_raster.h, `sectionActivated` in src/gui/timeline_view.h

## Phase 2: Foundational (Qt-free)

- [ ] T002 Add include/midigenesis/arrange/section_fill.h and src/arrange/section_fill.cpp: drumParts, defaultDrumPart ("first unlocked, else first, else 0"), previewSectionFill (validation order of data-model.md, partial locks refused, single locked notes kept and counted), commitSectionFill (fill.stale_preview), label() and text()

## Phase 3: User Story 1 - see the fill, keep it or discard it (P1)

- [ ] T003 [US1] Write tests/core_standalone/section_fill_check.cpp and register `core.section_fill` in tests/arrangement.cmake: only the part's notes in the fill bar differ, engine name kept, song unchanged by the preview, commit equals preview, repeatable, stale refused
- [ ] T004 [US1] Fill row in src/gui/section_edit_panel.h/.cpp: part, variation "1..9999", Preview fill, Keep fill, Discard fill; one preview at a time; `fillPreviewChanged()`
- [ ] T005 [US1] Shell in src/gui/studio_shell.cpp: set or clear the piano roll's proposal preview from the panel's fill preview
- [ ] T006 [US1] Write tests/gui/test_insert_fill.cpp and register `gui.insert_fill_preview_keep_undo` in tests/qt/CMakeLists.txt: preview changes nothing and shows on the roll, Discard, Keep is one undo step, Undo exact, workspace stores exactly one version on Keep and none on preview or Discard; the path by keyboard alone and accessible names (FR-012, SC-004)

## Phase 4: User Story 2 - refusals (P2)

- [ ] T007 [US2] Refusal cases in tests/core_standalone/section_fill_check.cpp and tests/gui/test_insert_fill.cpp: first section, no drum part, not a drum part, locked part, locked section, partial region lock, unchanged fill, song changed

## Phase 5: User Story 3 - timeline section (P2)

- [ ] T008 [US3] Connect `ArrangementTimelineView::sectionActivated` to `SectionEditPanel::setSection` in src/gui/studio_shell.cpp and test it in tests/gui/test_insert_fill.cpp

## Phase 6: Polish

- [ ] T009 Capability-map rows for the five controls in tools/repo_check/data/ux/capability-map.md; `mg_repo_check ux-capability` has 0 orphans
- [ ] T010 Paragraph in docs/guides/professional.md; dropped-list row for `core.section_fill` in tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core step drops it
- [ ] T011 Plant the failure (write at preview time) and record that `gui.insert_fill_preview_keep_undo` fails; plant the missing locks and the missing timeline link the same way
- [ ] T012 Build mg_core_tests and mg_studio_tests and run the feature tests plus the section inspector, timeline, responsive layout and shell tests

## Dependencies

T002 -> T003, T004 -> T005, T006; T007 after T006; T008 after T004; T009 to T012 last.

## Parallel example

T003 while T004 is written.

## Implementation strategy

MVP is Phase 3 (User Story 1).
