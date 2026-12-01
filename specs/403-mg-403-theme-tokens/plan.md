# Implementation Plan: MG-403 Theme tokens

**Branch**: `worktree-agent-af76bc302c08bd6af` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Core (Qt-free):
- `include/midigenesis/shell/theme.h`, `src/shell/theme.cpp`: `ThemeChoice {System, Light, Dark, HighContrast}`,
  `parseThemeChoice` (ids `system|light|dark|high-contrast`; unknown -> System), `resolveTheme(choice, systemDark,
  systemHighContrast) -> roll::Theme` (high contrast wins, then dark, else light), `themeId(roll::Theme)`.
- `include/midigenesis/shell/icons.h`, `src/shell/icons.cpp`: the 16 MG-312 icons embedded at configure time (as the
  token file, MG-410) and parsed from a strict SVG subset (absolute M/L/H/V/A/Z paths, rect with rx, circle; fill and
  stroke only `none|currentColor`) into flattened shapes; `builtinIcons`, `findIcon`, `embeddedIconFile`,
  `iconMask` (32x32 coarse mask for distinctness), `shellIconUses` (control -> icon), `saveStateIcon(headerSaveId)`.

Qt:
- `src/gui/semantic_icons.{h,cpp}`: `semanticIcon(id, colour)` (QIconEngine painting the shapes at the requested size
  and device pixel ratio), `paintSemanticIcon`, `setSemanticIcon(button, id)` (records `mgIcon`), and
  `recolourSemanticIcons(root)` after a theme change (each button's ButtonText colour; disabled mode its disabled
  colour).
- `MainWindow`: theme choice in `ui/theme` (`system` default; old values kept); View > Follow &system theme
  (`actionThemeSystem`) next to the three existing theme actions, exclusive and checked; the saved choice applied at
  construction end; the palette also set application-wide (menus and popups created later use it); system changes
  (colour-scheme hint signal; Windows high-contrast flag re-read then) re-applied while System is chosen; a test probe
  `setSystemThemeProbe` replaces the system reading.
- `StudioShell::applyTheme(roll::Theme)`: layered roll (`setTrackPalette` with the layer model, so custom colours
  reach the roll too), both arrangement timelines, track manager; called by MainWindow::applyTheme and on layer
  changes.
- `GlobalTransportBar`: Play, Stop and Loop with icons beside their text; `ProjectHeaderBar`: `headerSaveIcon` label
  painted with the save state's icon in the label's text colour (spoken name = the save state word).
- `scripts/artwork_check.py` (CTest `docs.artwork`): no image, icon-font or resource files under src/ and include/;
  every file in docs/round3/design/icons is named in the tokens and titled as a MidiGenesis original.

## Technical Context

C++20 MSVC /W4 /WX, Qt 6 Widgets; Windows high-contrast flag via `SystemParametersInfoW(SPI_GETHIGHCONTRAST)` in the
GUI layer only. Tests: `core.shell_icons` (16 icons parse; 120 pairs distinct; status words have icon+label; refusals;
arc flattening exact), `core.shell_theme` (resolution table, ids round trip, static_asserts), `test_theme_tokens`
(RUN_SERIAL; at scale 1 and 2: each choice applies token colours to window, application palette, roll, timelines,
track manager; restart keeps the choice; System follows the probe; icons beside text on transport buttons and header,
icon pixels drawn in the button text colour with >= 3:1 against the button background in all themes; track style per
stable ID equal across roll, timeline and palette rule for 200 random reorder/add/remove sequences),
`docs.artwork`. Regression: test_contrast_audit, test_noncolor_cues, test_track_manager_panel, test_timeline_view,
layered roll suites, shell suites, keyboard map.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass (theme and icons in mg_core; Win32 call only in the GUI) |
| V Test-first | Pass |
| VI Honest claims | Pass (contrast = design targets; no conformance claim) |
| VII Provenance | Pass (only the project's own MG-312 drawings; checked by docs.artwork) |

## Project Structure

```text
include/midigenesis/shell/{theme,icons}.h, src/shell/{theme,icons}.cpp, src/CMakeLists.txt (embed icons)
src/gui/semantic_icons.{h,cpp}, src/gui/mainwindow.{h,cpp}, src/gui/studio_shell.{h,cpp},
src/gui/global_transport_bar.cpp, src/gui/project_header_bar.{h,cpp}
tests/core_standalone/shell_{icons,theme}_check.cpp, tests/gui/test_theme_tokens.cpp, tests/shell.cmake,
scripts/artwork_check.py; docs/round3/ux/{keyboard.md,capability-map.md,theme-tokens.md}
docs/round3/research/mg-403-theme-tokens.md; sources S762, S763
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
