# Implementation Plan: MG-529 Accessible naming

**Branch**: worktree branch (spec dir `529-mg-529-accessible-naming`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Dependency divergence**: The predecessor MG-528 is done in this branch. MG-512..MG-526 are pending, and the lead moved this feature ahead. The track palette (MG-410) comes from main. The concurrent playback agent owns `src/gui/instrument_preview*`, `src/qt/playback*` and the transport service, so defects in those files go into the explicit exclusion table rather than being fixed here.

## Summary

1. **Qt-free wording** (mg_core, `pianoroll` module), in the new files `include/midigenesis/pianoroll/naming.h` and `src/pianoroll/naming.cpp`:
   - `colorWords(Rgba)`, which turns a colour into an approximate hue family plus light or dark.
   - `patternName(FillPattern)`.
   - `trackDescription(...)`, which composes "Track N, name, colour …, … pattern, role …, states".
2. **GUI scan** (`src/gui/accessible_naming.h/.cpp`): `namingDefects(QWidget* root)` returns one `NamingDefect` per rule violation:
   - missing, short or symbol-only names
   - a mnemonic marker left in the name
   - a name that repeats the role
   - duplicate button names within one owner
   - item views without a name or with an unheaded column
   - untitled or unnamed dialogs
   - toggles without a checkable state
   - labels whose caption hides their text

   It reads names via `QAccessible::queryAccessibleInterface(w)->text(QAccessible::Name)`.
3. **Fixes** found by the scan, in files this feature may edit:
   - Status labels move their caption to the accessible description, so the name is the live text: composer session, composer workbench, provider studio and the panels in `panels.cpp`, `mgl_editor.cpp`, `evaluation.cpp` and `generator_browser.cpp`.
   - Other defects are fixed where the scan finds them.
4. **Track list**: the Name cell gets a colour swatch (palette colour of the active theme) and `Qt::AccessibleTextRole` set to `trackDescription`. Mute, solo and lock check boxes keep their names. `TrackPanel::setColorTheme(roll::Theme)` is called from `MainWindow::applyTheme`.
5. **Tests**:
   - `tests/unit/test_track_naming.cpp` (core wording).
   - `tests/gui/test_accessible_naming.cpp` (scan of the window with each tabbed dock raised plus the 4 dialogs, planted negatives, track rows, live status).
   - `test_studio::accessibilitySmoke` extended to call `namingDefects`.
6. **Inventory**: `ux_inventory.cpp` records `spoken_name` per control. `ux_inventory.py` adds the gap `controls_without_actionable_name` (0 expected) and renders it.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX, Qt 6.11 (QAccessible API, available since Qt 5).
**Testing**: QtTest offscreen, RUN_SERIAL for window tests; the core unit test also runs in the Qt build.
**Constraints**:
- mg_core stays Qt-free (naming.cpp uses only standard C++).
- No network, no song data change.
- The concurrent agent's files are untouched.

## Constitution Check

- II: the core part stays Qt-free and network-free. Pass.
- V: a red-phase build before `accessible_naming.h` and `naming.h` exist. Planned.
- VI: the scan judges what Qt exposes, and the evidence says Narrator was not run (MG-540). Colour words are labelled approximate. Pass.

The post-design re-check is unchanged and passes.

## Rules (oracle)

| Rule | Applies to | Defect when |
|---|---|---|
| name.missing | actionable | spoken name empty |
| name.weak | actionable | fewer than 2 characters, or no letter |
| name.mnemonic | actionable | the name still contains a single '&' |
| name.role | actionable | the name ends with the role word ("button", "check box", "combo box", "edit", "list", "table") |
| name.duplicate | visible, enabled buttons | the same name, case-insensitive, under the same dock or dialog |
| view.name / view.heading | item views | no name, or an empty heading for a visible column |
| dialog.title / dialog.name | QDialog | empty window title or spoken name |
| toggle.state | checkable buttons and group boxes | the accessible state does not include checkable |
| label.hidden | QLabel with non-empty text and an explicit accessible name | the name does not contain the text |
