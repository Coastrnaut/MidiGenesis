# Tasks: The studio says before a plan is applied that a renamed part gets new notes

**Input**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/line.md](contracts/line.md)

A task box is ticked only from a build or test log (tick rule). Tests are committed before the code. MG-5373 comes first.

## Phase 1: Setup

- [ ] T001 Register backlog.mg_5374.mgl_window (tests/gui/test_mgl_editor.cpp, slot renamedPartInPreview) and backlog.mg_5374.workbench (tests/gui/test_composer_workbench.cpp, slot renamedPartBeforeLoad) in tests/qt/CMakeLists.txt

## Phase 2: Shared base

- [ ] T002 The sentence of contracts/line.md, made from the names of MG-5373, in include/midigenesis/mgl/renamed_parts.h and src/mgl/renamed_parts.cpp

## Phase 3: User Story 1, the preview of the MGL window (P1)

Independent test: backlog.mg_5374.mgl_window.

- [ ] T003 [US1] tests/gui/test_mgl_editor.cpp: one and two renamed parts give the line once, first in the preview; the accessibility interface gives it; song, version, undo and plan text unchanged; Apply possible
- [ ] T004 [US1] src/gui/mgl_editor.cpp: the line in front of the preview in previewPlan and in the fresh preview of applyPlan

## Phase 4: User Story 2, the workbench (P1)

Independent test: backlog.mg_5374.workbench.

- [ ] T005 [US2] tests/gui/test_composer_workbench.cpp: the line comes after the text is put in and before Load plan; it goes away when the text is changed back, emptied or loaded; it is text for the accessibility interface; nothing changed
- [ ] T006 [US2] src/gui/composer_workbench.h and src/gui/composer_workbench.cpp: the line under the plan field, renewed a moment after the text or the song changes

## Phase 5: User Story 3, no false alarm (P1)

Independent test: both tests.

- [ ] T007 [US3] In both tests: a part added in front, one removed, two in another order, a text that isn't a plan: no line

## Phase 6: Finish

- [ ] T008 Red log at the test commit and green log with the code; the other tests of quickstart.md
- [ ] T009 Rows for the new tests in tests/test-audit.tsv, written by the build that joins the branch
- [ ] T010 The owner's yes to the line before the feature joins

## Dependencies

T001, T003, T005 and T007 (one commit), then T002, then T004 and T006 in either order, then T008 to T010. User Story 1 alone is already useful.
