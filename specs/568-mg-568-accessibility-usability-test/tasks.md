# Tasks: MG-568 Accessibility usability test

**Input**: Design documents from `specs/568-mg-568-accessibility-usability-test/` (spec, plan, research, data-model,
contracts/journey-report.md, quickstart). Tests are required (constitution V: test-first).

## Phase 1: Setup

- [X] T001 Bind the feature and confirm the Release build of the worktree (configure, `cmake --build --preset windows-msvc-release -j 16`); log to `.autonomy/evidence/MG-568/build-release.log`

## Phase 2: Foundational (test-first)

- [X] T002 Write `tests/gui/test_keyboard_journey.cpp` (journey helper, pointer counter, register parser, JSON report per contracts/journey-report.md, steps KJ-01..KJ-21 in both shells) and register it in `tests/CMakeLists.txt` (RUN_SERIAL, offscreen, `MG_SOURCE_DIR` definition)
- [X] T003 [P] Write `scripts/keyboard_journey_check.py` with `--self-test` and register CTest `governance.keyboard_journey` and `governance.keyboard_journey_negative` in `tests/CMakeLists.txt`
- [X] T004 Red phase: run the journey test with no register and the checker with no document; save `.autonomy/evidence/MG-568/red-phase.log`

## Phase 3: User Story 1 - Keyboard-only journey in both shells (P1)

**Independent test**: `ctest -R test_keyboard_journey` writes a report with 21 steps per shell and 0 pointer events.

- [X] T005 [US1] Make every step reach its target with key events only in the classic window (Ctrl+G compose dialog, F6 regions, roll keys, Space/period, Ctrl+S with injected save path, Ctrl+K palette, F1) in `tests/gui/test_keyboard_journey.cpp`
- [X] T006 [US1] Same for the Studio 2.0 shell (Compose page description and Ctrl+Enter, Ctrl+2 Edit) in `tests/gui/test_keyboard_journey.cpp`
- [X] T007 [US1] Record "blocked by" for dependent steps and print every step with `qInfo` in `tests/gui/test_keyboard_journey.cpp`

## Phase 4: User Story 2 - Failure register (P1)

**Independent test**: an unregistered failure or a stale open row fails the test; the checker validates every row.

- [X] T008 [US2] Write the failure register (ID `KJ-F<n>`, Shell `classic`|`studio2`, Step from the catalogue, Observed, Owner feature `MG-NNN`, Status `open`|`closed`) from the real failing steps in `docs/round3/evaluation/keyboard-journey.md`
- [X] T009 [US2] Compare failed steps with open rows (unregistered and stale lists) in `tests/gui/test_keyboard_journey.cpp`

## Phase 5: User Story 3 - Owner observations separated (P1)

**Independent test**: the checker requires every owner check pending and rejects Narrator or human claims.

- [X] T010 [US3] Write the owner checks table (KB1, NR1..NR5, HC1..HC3, FP1, evidence class owner-walkthrough, status pending), the owner record form (KB1 keyboard-only pass and Narrator, MG-315/MG-540 rules), automated evidence relied on (journey test, MG-541 gate, Axe.Windows scan, all automated), limitations, forbidden claims and evidence status in `docs/round3/evaluation/keyboard-journey.md`
- [X] T011 [P] [US3] Link the document from `docs/round3/evaluation/protocol.md` (W7) and `docs/round3/evaluation/records/README.md` (KB record naming)

## Phase 6: Polish

- [X] T012 Run the journey with `MG_KEYBOARD_JOURNEY_REPORT` set; save `keyboard-journey.json`, `test_keyboard_journey.txt`, `ctest-release-targeted.log`, `ctest-governance-docs.log` under `.autonomy/evidence/MG-568/`
- [X] T013 Qt-free core Release configure/build/test (no core change expected; proves untouched): `core-*.log` under `.autonomy/evidence/MG-568/`
- [X] T014 Write `.autonomy/evidence/MG-568/README.md` and commit the feature

## Dependencies

T001 → T002/T003 → T004 → US1 (T005-T007) → US2 (T008-T009) → US3 (T010-T011) → Polish. US3 document work (T010)
can be drafted in parallel with US1 once T003 exists.

## Implementation strategy

MVP is US1 plus US2 (journey with tracked failures); US3 completes the acceptance (observations separated).

## Phase 7: Convergence

- [X] T015 Justify the `src/gui/mainwindow.cpp` unfold fix (KJ-F8 closed) in `.autonomy/evidence/MG-568/README.md` and rerun the GUI tests touching View > Composer workbench, panels and folds (`test_keyboard_action_map`, `test_shell_parity`, `test_focus_traversal`, `test_panel_areas` or equivalent) per FR-008 (unrequested)
- [X] T016 Check that the step IDs equal KJ-01..KJ-21 exactly in `tests/gui/test_keyboard_journey.cpp` per contracts/journey-report.md (partial)
