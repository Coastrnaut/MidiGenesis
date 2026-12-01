# Tasks: MG-539 First-run accessibility

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/first-run-keys.md](contracts/first-run-keys.md)
**Tests**: required (test-first, constitution V). Red phase recorded in `.autonomy/evidence/MG-539/`.

## Phase 1: Setup

- [X] T001 Merge main with MG-535..538 into the worktree (text size, reduced motion, alerts, keyboard reference) before touching `src/gui/simple_compose_page.cpp`

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write Qt-free check `tests/core_standalone/shell_first_run_check.cpp` (register `shell_first_run_check` in `tests/shell.cmake`): next-action table of data-model.md including alternatives (Created -> listen + alt edit; Created+unavailable -> edit + alt listen "Try listening again"; Listened -> edit, no alt), `playbackUnavailable()` only in Created and cleared by `start`, status text says "not available" with no percentage, `keyboardGuide` with present and empty keys, `guideText`, `isFirstRun` (FR-003, FR-004, FR-006, FR-007)
- [X] T003 [P] Write GUI test `tests/gui/test_first_run_accessibility.cpp` (RUN_SERIAL, register in `tests/CMakeLists.txt`): pointer-event counter on the application; first-run focus; Ctrl+Enter create; Tab order; Ctrl+S save attached and unattached (injected save path); no network; negatives (empty description, cancelled save dialog, stored workspace keeps focus); guide keys bound; Ctrl+Return unbound in the window map (FR-001..FR-009, SC-001..SC-004)
- [X] T004 Build and run T002/T003 against the unchanged code; save the failing output as `.autonomy/evidence/MG-539/red-phase.log`

## Phase 3: User Story 1 - keyboard-only first song (P1)

- [X] T005 [US1] Add `isFirstRun`, `GuideStep`, `keyboardGuide`, `guideText` to `include/midigenesis/shell/simple.h` and `src/shell/simple.cpp`
- [X] T006 [US1] Ctrl+Return / Ctrl+Enter widget shortcuts on the description and one-shot first-run focus in `src/gui/simple_compose_page.{h,cpp}`
- [X] T007 [US1] First-run detection in `StudioShell::restoreState()` (`src/gui/studio_shell.cpp`) arming the page focus
- [X] T008 [US1] `MainWindow::setSavePathProvider` in `src/gui/mainwindow.{h,cpp}` used by File > Save and the close path; "Save song" button `simpleSave` triggering `actionSave`; saved-file text in the save label

## Phase 4: User Story 2 - listening optional (P1)

- [X] T009 [US2] `NextAction::altId/altLabel` and `FirstSongFlow::playbackUnavailable()` in `include/midigenesis/shell/simple.h`, `src/shell/simple.cpp`
- [X] T010 [US2] Alternative button `simpleAltNext` and the playback-unavailable path after Listen in `src/gui/simple_compose_page.cpp`; state changes announced as text (MG-537 announcement when available)

## Phase 5: User Story 3 - keyboard guide (P2)

- [X] T011 [US3] Guide label `simpleKeyboardGuide` built from the live key map (`KeyActionMap::find`) in `src/gui/simple_compose_page.cpp`, refreshed when bindings change

## Phase 6: Polish and verification

- [X] T012 Update `docs/round3/ux/keyboard.md`, `docs/round3/ux/capability-map.md`, regenerate the UX inventory (`scripts/ux_inventory.py`), and keep `test_simple_mode` green (MG-394 regression, NFR-003)
- [X] T013 [P] Research note `docs/round3/research/mg-539-first-run-accessibility.md`; sources S780.. in `docs/research/sources.json`, `docs/research/source-register.md`, `docs/round3/research/research-review.md`; `python -I scripts/research_check.py`
- [X] T014 Release build (-j 16), targeted ctest (`shell_first_run|test_first_run_accessibility|test_simple_mode|test_keyboard_action_map|ux|governance|docs`), Qt-free core build and core ctest; logs in `.autonomy/evidence/MG-539/`
- [X] T015 Evidence README `.autonomy/evidence/MG-539/README.md` stating automated scope; owner keyboard-only and Narrator pass (W7, MG-540) is optional real validation and stays pending

## Dependencies

T001 -> T002/T003 -> T004 -> US1 (T005..T008) and US2 (T009..T010) -> US3 (T011) -> T012..T015. T002 and T003 are
parallel (different files). MVP: US1 + US2 (both P1).

## Optional real validation (not automated, owner only)

- Owner keyboard-only first run and Narrator reading of the guide and states: MG-315 W7 / A4 / A5, recorded by MG-540; pending.

## Phase 7: Convergence

- [X] T016 Record in the evidence README that Ctrl+Enter is handled by an event filter on the description instead of the planned widget QShortcut (same key scope and behaviour; covered by test_first_run_accessibility) per plan: GUI design (partial)
- [X] T017 Record as a limitation that Space-to-press is applied to the Compose page buttons only and hand the window-wide audit to MG-541 per FR-002, US1/AC2 (partial)
