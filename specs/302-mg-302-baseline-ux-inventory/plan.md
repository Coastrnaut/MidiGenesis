# Implementation Plan: MG-302 Baseline UX inventory

**Branch**: `worktree-agent-a412c00394fbe84b7` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/302-mg-302-baseline-ux-inventory/spec.md`

## Summary

A native C++ developer tool `ux_inventory` (Qt Widgets, links `mg_gui`) builds the real `MainWindow` with
isolated temporary options, walks its live object tree (menu bar, `QAction`s, `QDockWidget`s, interactive
controls of each dock and the central editors, keyboard shortcuts) and opens the non-modal-capable dialogs
(`CompositionWizard`, `ExtensionsDialog`, `ConsentDialog`) without `exec()`; it prints one canonical JSON
document ("live" part). A Python script `scripts/ux_inventory.py` adds the source-scanned static dialogs
(`QFileDialog::get*`, `QMessageBox::*`, `QInputDialog::get*`, modal `exec()` sites in `src/gui/*.cpp`), computes
gaps (docks without a menu entry, actions without shortcuts, controls without internal/accessible names,
duplicate shortcuts), writes `docs/round3/ux/inventory.json` and renders `inventory.md`. `check` mode
regenerates into memory, compares byte-for-byte with the committed files, and verifies every backticked
identifier in the hand-written `docs/round3/ux/baseline-review.md` resolves. Screenshot mode (`--screenshots DIR`)
uses `QWidget::grab()` on the main window (three themes) and each dock's content widget, writes PNGs and a
manifest labelled "actual" with method/platform/theme/size/SHA-256; the Python `screenshots` command runs it
under the `offscreen` and `windows` platforms and files images by the 200 KB rule.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX via `mg_apply_flags`), Python 3.10+ standard library only.

**Primary Dependencies**: Qt 6 Widgets (already required by `mg_gui`); no new third-party code.

**Storage**: Files only: `docs/round3/ux/inventory.json`, `inventory.md`, `baseline-review.md`,
`screenshots/*.png` + `screenshots/manifest.json`; large images in `.autonomy/evidence/MG-302/screenshots/`.

**Testing**: CTest `ux.inventory_drift` (tool + script check), `ux.inventory_negative`
(`tests/scripts/test_ux_inventory.py`, synthetic inputs), both under Release preset.

**Target Platform**: Windows x64 desktop; `offscreen` QPA for CTest, `windows` QPA additionally for screenshots.

**Project Type**: Desktop application developer tooling + documentation.

**Performance Goals**: Inventory run under 30 s (CTest timeout 120 s).

**Constraints**: No network objects created; temp settings only; no user-profile or absolute path in output;
studio behaviour unchanged; mg_core untouched.

**Scale/Scope**: 7 menus, ~25 actions, 14 docks, a few hundred controls, ~25 dialog sites.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: native MSVC/Qt tool built by existing presets; Python only for dev checking (as existing governance checks). |
| II Qt-free core | Pass: no core change; tool lives under `tests/tools/`, links `mg_gui` only when `MIDIGENESIS_BUILD_QT`. |
| III Offline/optional integrations | Pass: panels constructed in offline default; no request issued; credential store is an in-memory test store. |
| IV MIDI correctness | N/A. |
| V Test-first evidence | Pass: red-phase log of drift/negative tests before implementation; evidence under `.autonomy/evidence/MG-302/`. |
| VI Honest claims | Pass: screenshots labelled actual + method; no usability claims; automation is not user research. |
| VII Privacy/licence | Pass: paths scrubbed/refused; no keys; MIT preserved. |
| Studio 2.0 rules | Pass: read-only inventory; no mutation of music state; no durable-workspace change required. |

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/302-mg-302-baseline-ux-inventory/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md     # tool + script interface (schema in data-model.md)
├── checklists/requirements.md, checklists/ux-inventory.md
└── tasks.md
```

### Source Code (repository root)

```text
tests/tools/ux_inventory.cpp          # live widget-tree enumerator + grab() screenshots
tests/CMakeLists.txt                  # target ux_inventory + ux.inventory_drift / ux.inventory_negative
scripts/ux_inventory.py               # generate | check | screenshots; source scan, gaps, md render, ref check
tests/scripts/test_ux_inventory.py    # negative tests on synthetic inventories
docs/round3/ux/inventory.json|.md     # generated, committed
docs/round3/ux/baseline-review.md     # curated workflows, duplicates, gaps (refs checked)
docs/round3/ux/screenshots/           # <=200 KB actual captures + manifest.json
docs/round3/research/mg-302-baseline-ux-inventory.md
docs/research/sources.json, source-register.md  # S300..S302
```

**Structure Decision**: tool under `tests/tools/` (like `hybrid_run`), since it is developer tooling and not
shipped; Python under `scripts/` next to the other governance checkers.

## Complexity Tracking

None.
