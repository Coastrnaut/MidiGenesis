# Implementation Plan: MG-314 Usability baseline

**Branch**: `worktree-agent-ae8858f6e6993b9aa` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/314-mg-314-usability-baseline/spec.md`

## Summary

Add an offscreen Qt measurement tool, `ux_baseline` (tests/tools/ux_baseline.cpp), that builds the real
`mg::gui::MainWindow` with isolated temporary state and replays the MG-303 novice and experienced plans of
J1..J6 with synthetic input (QTest mouse and key events on the menu bar, menus, panels, dialogs and shortcuts).
Each executed step records the input it delivered (clicks, pointing gestures, button presses, command chords,
keystrokes incl. modifiers, typed characters), the dialogs that opened (counted by a `QEvent::Show` filter on
dialog windows) and the target's discoverability at step start. Each plan ends with a post-condition oracle
and is timed with `QElapsedTimer` (monotonic). Five failure probes replay MG-303 failure points. The tool
prints raw JSON. `scripts/ux_baseline.py` runs the tool N times, adds environment and source revision,
summarises timing (min/median/max/stdev), computes a keystroke-level-model prediction (S430, S431), writes
`docs/round3/ux/usability-baseline.json` and renders `usability-baseline.md` from it. Its `check` mode reruns the
tool (3 runs) and fails on any count/outcome/discoverability/probe drift, stale Markdown, missing label,
inventory or task-analysis mismatch, path leak, or timing ceiling. No studio code changes.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX via `mg_apply_flags`), Python 3 (stdlib only, run with `-I`)
**Primary Dependencies**: Qt 6 Widgets + Qt Test (already linked by GUI tests), `mg_gui`
**Storage**: temporary directory per plan run (QTemporaryDir); committed outputs are JSON + Markdown
**Testing**: CTest `ux.usability_baseline` (RUN_SERIAL; starts the studio) and `ux.usability_baseline_negative`
(Python, mutates copies of the committed JSON/Markdown)
**Target Platform**: Windows x64, Qt `offscreen` platform plugin only (the tool refuses other platforms)
**Project Type**: desktop application; this feature adds a test tool + script + docs
**Performance Goals**: 3-run check in under 120 s (NFR-001); per plan run ceiling 30 s
**Constraints**: no network objects (tool fails if any `QNetworkAccessManager` exists), no audio device,
empty in-memory credential store, no user-profile or temp paths in outputs, core stays Qt-free (tool is in
the Qt-only part of tests/CMakeLists.txt)
**Scale/Scope**: 12 plans (6 journeys x 2 levels), 5 probes, ~48 steps

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: MSVC/CMake target in existing presets; no new dependency. |
| II Offline deterministic core | Pass: core untouched; tool is offline; counts deterministic (NFR-002). |
| III Modular / optional integrations | Pass: no provider, consent prompter injected to deny. |
| IV MIDI correctness | Not affected (export journey only checks files exist and parse via the core loader). |
| V Test-first evidence | Pass: Python check and negative tests written first; red log recorded; evidence under `.autonomy/evidence/MG-314/`. |
| VI Honest measurement | Pass: report labelled "automated measurement - not user research"; KLM prediction labelled as model; host and variance reported; timings never invented. |
| VII Privacy | Pass: no hostname, user name, paths or secrets recorded; CPU model and OS version only. |
| Studio 2.0 | Pass: no mutation paths added; measures the current studio as a pre-Round-3 baseline. |

Post-design re-check: unchanged (no violations; Complexity Tracking empty).

## Design

### Harness structure (tests/tools/ux_baseline.cpp)

- `Recorder`: per-step counters and gesture string (`P`=pointing, `B`=button press/release, `K`=keystroke,
  modifier keys counted as their own K per S431). Helpers `click(widget, pos)`, `dclick`, `chord(widget, key,
  mods)`, `type(widget, text)`, `menu(menuBar, menuTitleObjectName, actionObjectName)` (2 clicks: title, item),
  `mnemonic(...)`. All input goes through QTest (S432).
- Dialog counting: an application event filter records each distinct top-level `QDialog` that receives
  `QEvent::Show` while a plan runs.
- Modal dialogs: before a step that opens one, the plan pushes a handler; a 5 ms `QTimer` polls
  `QApplication::activeModalWidget()` and runs the handler inside the nested event loop. An unexpected modal
  dialog is recorded, rejected with `QDialog::done(Rejected)` and makes the run a `script_error`.
- File dialogs: `AA_DontUseNativeDialogs`; the handler sets the dialog directory to the run's output folder
  (assumption in the spec), then types the file name into the `fileNameEdit` line edit and presses Enter, or
  for a directory dialog clicks the accept button.
- Discoverability at step start: `visible` (widget `isVisible()` and non-empty visible region, or action in a
  top-level menu), `via_menu`, `hidden` (dock tab not raised / closed), `accessible_name`, `shortcut`. If the
  target is hidden, the harness raises its dock and records `assist` (uncounted navigation a user would have
  to discover) so the step can still be performed.
- Waits (background compose job, composer session run) poll every 5 ms with a 30 s bound; timeout =>
  `script_error`.
- Fresh `MainWindow` per plan run with `Options{settings, journal, library, extensions in temp; autosaveMs=0;
  audioDevice=false; MemoryStore}`; recovery and close deciders keep their production QMessageBox defaults
  only where the journey needs them (J5), otherwise injected; consent prompter injected to deny.
- Timing: `QElapsedTimer` (monotonic, S433) from first input to satisfied post-condition; `setup_ms`
  separately.
- Fixtures: `--plan` MGL file (tests/fixtures/mgl/workbench/plan.mgl, original material) for J3 and J4.

### Journeys (steps mirror MG-303 tables; ids and refs are checked against task-analysis.md)

| Plan | Preconditions (uncounted setup) | Post-condition oracle |
|---|---|---|
| J1 novice/experienced | empty song | notes > 0 after compose job; playback started; project file exists, loads, document not dirty |
| J2 novice/experienced | composed multi-track song (seed 5, `synthwave`) with clean undo | track switched in roll; note added; chord changed (novice); undo reverted last edit |
| J3 novice | song open | plan stored; proposals > 0; compare enabled approve; approve changed fingerprint |
| J3 experienced | song with stored plan (fixture loaded) | proposal approved (one undo step) |
| J4 novice | none (N1 starts the session) | after restart the session panel has 0 proposals: outcome `not_possible` |
| J4 experienced | session running from brief; MGL plan text in MGL panel | same restart oracle: `not_possible` |
| J5 both | window A composed, dirty, journal written, A destroyed without close; window B checks recovery | B score equals journaled score; project saved |
| J6 both | composed song | output folder named after the title holds the song MIDI and stem files |

Probes: J1-F5 (cancel save dialog -> still dirty, no file), J3-F1 (wizard song -> Generate proposals refused,
status text recorded), J4-F2 (session proposals lost after restart), J5-F1 (No at prompt -> journal gone),
J6-F3 (directory dialog has no output-name field; folder name equals title).

### Script (scripts/ux_baseline.py)

- `run --tool T --plan P --runs N --out RAW.json` (debug helper), `write --tool T --plan P --runs 10`,
  `check --tool T --plan P --runs 3 [--json J --md M]`, `render --json J` (prints Markdown).
- Adds `environment.source_revision` (`git rev-parse --short HEAD`, or `unknown`), date, runs.
- Timing summary per plan: samples, min, median, max, stdev (population), and per-probe nothing.
- KLM per plan: M before each primary step, `P`=1.10, `B`=0.10, `K`=0.28, `H`=0.40 inserted at each switch
  between mouse and keyboard gestures (hands start on the mouse), M=1.20 (S431, refining S430).
- Check: counts equal; primary count equals MG-303 summary; every ref in inventory.json; step ids and refs
  match the MG-303 table rows; label present in JSON and Markdown; Markdown equals render(committed JSON);
  no `C:\Users`, temp-dir or e-mail patterns; each run below 30 000 ms; total under 120 s.

## Project Structure

### Documentation (this feature)

```text
specs/314-mg-314-usability-baseline/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/ux-baseline-cli.md
├── checklists/requirements.md, checklists/measurement.md
└── tasks.md
```

### Source Code (repository root)

```text
tests/tools/ux_baseline.cpp            # harness (Qt, offscreen)
tests/CMakeLists.txt                    # target + ux.usability_baseline (RUN_SERIAL)
tests/round3_ux.cmake                   # ux.usability_baseline_negative (Python only)
tests/scripts/test_ux_baseline.py       # negative suite
scripts/ux_baseline.py                  # runner, renderer, checker
docs/round3/ux/usability-baseline.json  # committed measurement
docs/round3/ux/usability-baseline.md    # rendered report
docs/round3/research/mg-314-usability-baseline.md
docs/research/sources.json, docs/research/source-register.md   # S430..S434
.autonomy/evidence/MG-314/              # red/green logs
```

**Structure Decision**: follow the MG-302 pattern (C++ tool emits JSON, Python script owns rendering and
drift checking) so the Qt-free core build still runs the Python negative suite.

## Complexity Tracking

None.
