# Tasks: MG-302 Baseline UX inventory

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Tests**: required (constitution V, spec FR-011). Test-first: red-phase log before implementation.

## Phase 1: Setup

- [X] T001 Create `docs/round3/ux/` and `docs/round3/ux/screenshots/` folders and `.autonomy/evidence/MG-302/`
- [X] T002 Add research sources S300..S302 to docs/research/sources.json and docs/research/source-register.md; extend the allowed `informs` range in scripts/research_check.py to MG-581 (round 3) without requiring round 3 coverage; write docs/round3/research/mg-302-baseline-ux-inventory.md

## Phase 2: Foundational (tests first)

- [X] T003 Write negative tests in tests/scripts/test_ux_inventory.py: synthetic live JSON -> `build()` produces unique ids, gaps (dock without menu action, action without shortcut, control without accessible name, duplicate shortcut), counts; `check_refs()` fails on an unknown backticked id and passes on known ids; drift comparison reports changed id; path-leak detector rejects `C:\` / `\Users\` strings
- [X] T004 Register CTest `ux.inventory_negative` and `ux.inventory_drift` (Qt env PATH, QT_QPA_PLATFORM=offscreen, TIMEOUT 120) in tests/CMakeLists.txt; run both before implementation and save red log to .autonomy/evidence/MG-302/red-phase.log

## Phase 3: User Story 1 - machine-generated inventory (P1)

**Independent test**: `ctest -R ux.inventory` passes; altering one committed entry fails drift.

- [X] T005 [US1] Implement tests/tools/ux_inventory.cpp: build MainWindow (temp QTemporaryDir settings/journal/library, autosaveMs=0, audioDevice=false, in-memory CredentialStore), enumerate menus/actions (text without '&', objectName, portable + native shortcut, mnemonic, checkable, status tip), docks (area, tab group via tabifiedDockWidgets, visible, raised, panel class), controls of each dock and the central splitter (types per spec clarification; id scheme `control:<owner>/<key>`), widget-local QAction/QShortcut, live dialogs CompositionWizard/ExtensionsDialog/ConsentDialog (constructed, never exec()); write JSON via temp file + rename; exit 3 on path leak; exit 1 with `ERROR network object present` if any QNetworkAccessManager exists under the window or the opened dialogs (analyze U1)
- [X] T006 [US1] Add target `ux_inventory` (links mg_gui, Qt6::Widgets) in tests/CMakeLists.txt with mg_apply_flags (/W4 /WX)
- [X] T007 [US1] Implement scripts/ux_inventory.py: `build(live, src_root)` merges source-scanned dialogs (QFileDialog::get*, QMessageBox::*, QInputDialog::get*, ConsentDialog exec sites; entry = enclosing action objectName or panel class; startup/close for recovery and unsaved-changes), maps `shows_dock` from View actions, computes gaps and counts, sorts; `render_md()`; `generate`/`check` commands with `DRIFT` lines
- [X] T008 [US1] Generate docs/round3/ux/inventory.json and docs/round3/ux/inventory.md; run twice and compare hashes (determinism, SC-002)
- [X] T009 [US1] Independent count oracle in check: count `addMenu(`/`act(` names and `dock(` objectNames in src/gui/mainwindow.cpp source and compare with the inventory (SC-001)

## Phase 4: User Story 2 - actual screenshots (P1)

**Independent test**: screenshots command writes PNG + manifest with label "actual" for window and each dock.

- [X] T010 [US2] Add `--screenshots DIR` to tests/tools/ux_inventory.cpp: grab() main window in light/dark/high-contrast and each dock widget (light), manifest with label, method, platform (QGuiApplication::platformName()), theme, subject, width, height, bytes, sha256
- [X] T011 [US2] Add `screenshots` command to scripts/ux_inventory.py: run under offscreen and windows platforms; files of at most 200 KB (204800 bytes) -> docs/round3/ux/screenshots/, larger -> .autonomy/evidence/MG-302/screenshots/; write docs/round3/ux/screenshots/manifest.json with location
- [X] T012 [US2] Capture screenshots and inspect a sample visually to confirm they are real renders (not blank)

## Phase 5: User Story 3 - catalog (P2)

**Independent test**: check passes; an invented id in the review fails it.

- [X] T013 [US3] Write docs/round3/ux/baseline-review.md: current workflows (compose, edit, plan/MGL, composer session, workbench, provider setup, audition/playback, export, library, extensions, recovery, theme/accessibility), duplicate controls (provider configuration in Models vs Provider studio vs session provider checkbox; composer session vs workbench; compose wizard vs generators vs MGL apply; View shows only two docks), known gaps from inventory, screenshot table labelled actual; every reference as backticked inventory id
- [X] T014 [US3] Hook reference check into `check` (UNRESOLVED lines)

## Phase 6: Polish

- [X] T015 (Debug build skipped per lead speed rule 2026-11-30; lead gate/CI compile Debug) Build Debug and Release, Qt-free core build + core tests, run `ctest -R "ux\.|studio.startup|research"` and `python -I scripts/research_check.py`; save logs to .autonomy/evidence/MG-302/
- [x] T016 Commit scoped MG-302 changes (no ledger edits)

## Dependencies

T001-T002 -> T003-T004 (red) -> T005-T009 (US1) -> T010-T012 (US2) -> T013-T014 (US3) -> T015-T016.
US2 and US3 depend on the US1 tool. [P] opportunities: T002 alongside T003.

## Requirement map

FR-001..006 -> T005/T007; FR-007 -> T008; FR-008/009 -> T010/T011; FR-010 -> T007/T013/T014; FR-011 -> T003/T004/T009; FR-012/015 -> T015; FR-013 -> T003/T005; FR-014 -> T007.

## Optional real validation (separate, not automated)

- Owner looks at the studio on a real Windows desktop and compares with the captures (not required; not claimed).

## Phase 7: Convergence

- [X] T017 Make `screenshots` in scripts/ux_inventory.py capture into a staging directory and replace committed PNGs/manifest only after every platform run succeeded per FR-013 (partial)
- [X] T018 Record in specs/302-mg-302-baseline-ux-inventory/research.md and docs/round3/research/mg-302-baseline-ux-inventory.md that committed captures default to the windows platform because offscreen renders no glyphs on Windows hosts per plan R2 (contradicts)

- Lead verification 2026-11-30: closing run/commit tasks confirmed done (feature commit present; logs under .autonomy/evidence/MG-302/); Debug build skipped per owner speed rules, compiled by the lead gate.
