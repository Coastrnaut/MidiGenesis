# Tasks: MG-3122 Previous view returns to bar 12

**Input**: spec.md, plan.md, research.md, contracts/test-contract.md
**Tests**: this id is a test addition

**CTest regex**: `^backlog\.(rr05_0014\.ac01_view_back_bar12|cap_0570\.ac01_back_forward_view_history)$`

**Planted faults** (temporary edits in src/gui/studio_shell.cpp `stepView`, each must fail backlog.rr05_0014.ac01_view_back_bar12, then be reverted):
- PF-1: skip `vp.scrollX = to->scrollX;` (the restore keeps the current horizontal scroll).
- PF-2: skip `vp.zoom = roll::Zoom{to->zoomNum, to->zoomDen};`.
- PF-3: skip `vp.rowHeight = to->rowHeight;` (the value the existing case `backAndForward` doesn't compare).
- PF-4: skip `vp.scrollY = to->scrollY;`.
  Patches in C:/GIT/MidiGenesis-tmp/spec-handover: planted-3122-pf1-scrollx.patch, planted-3122-2-zoom-g36.patch, planted-3122-3-rowheight-g36.patch
  and planted-3122-pf4-scrolly.patch. backlog.cap_0570 runs the whole program, the new slot included, so it fails too; what still passes with
  PF-3 and PF-4 is its case `backAndForward`. That is the gap that the new case closes. The logs of 2026-12-24 are of the code before the join.

## Phase 1: Setup

- [ ] T001 Read tests/gui/test_view_history.cpp (song(), View, backAndForward with look and rest), src/gui/studio_shell.cpp:2333-2373 (shownPlace, stepView), include/midigenesis/shell/view_history.h and the row height and zoom values `Viewport::validate()` accepts (include/midigenesis/pianoroll/), so the chosen values are valid and not changed by clampScroll

## Phase 3: User Story 1 - back to bar 12 (P1)

**Goal**: Alt+Left after bar 12, bar 40 restores bar 12's zoom, row height, horizontal and vertical scroll; song unchanged.
**Independent test**: backlog.rr05_0014.ac01_view_back_bar12.

- [ ] T002 [US1] Add slot `barTwelveThenForty` to tests/gui/test_view_history.cpp: same window setup as `backAndForward`; a local `set(den, rowHeight, bar, scrollY)` that changes `roll->unfoldedViewport()` (zoom {1, den}, rowHeight, scrollX = absX((bar - 1) * 1920), scrollY), calls `restoreUnfoldedViewport` and returns `s->captureViewSession()`; bar 12 with den 4, row height 12, scrollY 120 (or the nearest values T001 found valid, each different from bar 40's), wait until `viewResting()` is over (at most 30 s); record `toJson(comp()).dump()`, `revisionToken()`, `canUndo()` (a minimum check of the undo state; the revision and song bytes are the main proof) and the active track; bar 40 with den 16, row height 6, scrollY 0, no wait; `QTest::keyClick(roll, Qt::Key_Left, Qt::AltModifier)`; QCOMPARE zoomNum, zoomDen, rowHeight, scrollX and scrollY with bar 12's capture, the status "Previous view.", and the recorded song JSON, revision, canUndo and active track
- [ ] T003 [US1] Register `add_test(NAME backlog.rr05_0014.ac01_view_back_bar12 COMMAND mg_studio_tests test_view_history barTwelveThenForty)` in tests/qt/CMakeLists.txt after line 851 with RESOURCE_LOCK qt-offscreen, TIMEOUT 300 and the offscreen ENVIRONMENT, with a `# MG-3122` comment

## Phase 4: Polish

- [ ] T004 Run the regex through the test token; if a value does not come back, fix `StudioShell::stepView` under this id (spec Assumptions) and rerun
- [ ] T005 Run PF-1..PF-4 one at a time; record that each fails the new test (and that the case `backAndForward` still passes with PF-3 and PF-4); revert

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005.

## Strategy

One commit after T003, one after T005.

## Phase 5: Convergence

- [ ] T006 Add the slot `barTwelveThenForty` to tests/gui/test_view_history.cpp comparing zoomNum, zoomDen, rowHeight, scrollX and scrollY after Alt+Left, plus song JSON, revision, canUndo and active track per FR-001, FR-002, SC-001, SC-002 (missing)
- [ ] T007 Register backlog.rr05_0014.ac01_view_back_bar12 (mg_studio_tests test_view_history barTwelveThenForty) in tests/qt/CMakeLists.txt with the offscreen environment, label it for the gate and run it in a gate per FR-004, FR-005 (missing)
- [ ] T008 Run planted faults PF-1..PF-4 against the new test and record that each fails it per FR-003, SC-003 (missing)
