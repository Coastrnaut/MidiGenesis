# Implementation Plan: MG-568 Accessibility usability test

**Branch**: `568-mg-568-accessibility-usability-test` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/568-mg-568-accessibility-usability-test/spec.md`

## Summary

Automate the MG-315 W7 keyboard-only journey (W1 steps 1-4 plus save, the NR2 track/roll path, W3 steps 1-3 plus
reject, the NR5 keyboard reference) in both studio shells as one Qt Test (`test_keyboard_journey`), with soft per-step
checks, a pointer-event counter, a JSON step report and a comparison with a failure register kept in
`docs/round3/evaluation/keyboard-journey.md`. The same document separates automated results from owner checks
(keyboard-only pass, Narrator NR1..NR5, high contrast HC1..HC3, FastPass tab stops), all pending, with a record form.
A Python checker (`scripts/keyboard_journey_check.py`, with `--self-test`) validates the document. No product change is
planned; any defect found is tracked, not hidden.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX), Python 3.10+ (standard library only)
**Primary Dependencies**: Qt 6 Widgets and Qt Test (GUI test only); existing studio targets (`mg_gui`)
**Storage**: none new; the register is a Markdown table in the repository; the JSON report goes to an evidence path
**Testing**: Qt Test on the offscreen platform (`RUN_SERIAL`, it drives the full window); CTest Python checks
**Target Platform**: Windows x64 native
**Project Type**: desktop application test plus governance checker
**Performance Goals**: the journey test finishes well under the default CTest timeout (two shells, one composition each)
**Constraints**: key events only; 0 pointer events; no network object; no window on screen (offscreen); core untouched
**Scale/Scope**: about 18 steps per shell, two shells

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | pass: MSVC/CMake/Qt test target only |
| II Offline core | pass: no core change; no network object (checked in the test) |
| III Optional integrations | pass: no provider, no download |
| IV MIDI correctness | n/a: no MIDI path changed |
| V Test-first evidence | pass: red phase (checker missing document; test with an empty register fails on the real failures) recorded before the document and register exist |
| VI Honest claims | pass: automated results labelled automated; owner checks pending; forbidden-claim checker |
| VII Privacy | pass: no names, paths or keys in records; record form reuses MG-315 rules |
| Studio 2.0 rules | pass: no edit path added; the journey uses the production commands |

Post-design re-check: unchanged, no violations; no complexity tracking needed.

## Design

### Journey test (`tests/gui/test_keyboard_journey.cpp`)

- `Journey` helper: holds the shell name, a `QVector<Step>` (id, ref, keys, ok, detail) and `check(id, ref, keys, ok,
  detail)`; `blocked(id, by)` records a failed step "blocked by <id>".
- `PointerCounter` (same event list as MG-539) installed on `qApp` for the whole run of each shell.
- Keys go only to `QApplication::focusWidget()` (or the active modal / popup widget) with `QTest::keyClick(s)`.
- Commands without keys: `Ctrl+K`, type the command label, `Enter` (command palette).
- Modal dialogs (classic compose dialog, keyboard reference): the journey keeps sending keys to the focus widget,
  which is inside the dialog; a `QTimer`-driven key script is used for `exec()` dialogs.
- Step catalogue (IDs shared by both shells, `KJ-` prefix):
  `KJ-01 first-song-describe`, `KJ-02 first-song-create`, `KJ-03 open-editor`, `KJ-04 tracks-focus`,
  `KJ-05 tracks-active-change`, `KJ-06 roll-focus`, `KJ-07 roll-note-cursor`, `KJ-08 roll-switch-track`,
  `KJ-09 play`, `KJ-10 stop`, `KJ-11 save`, `KJ-12 workbench-open`, `KJ-13 plan-load`, `KJ-14 generate`,
  `KJ-15 select-proposal`, `KJ-16 compare`, `KJ-17 audition`, `KJ-18 reject`, `KJ-19 keyref-open`,
  `KJ-20 keyref-search`, `KJ-21 keyref-close-focus`.
- Verdict per shell: pointer count 0; set of failed step IDs == set of open register entries for that shell; no
  network object; report printed with `qInfo` and appended to the JSON file named by `MG_KEYBOARD_JOURNEY_REPORT`.

### Register parsing

The test reads `MG_SOURCE_DIR/docs/round3/evaluation/keyboard-journey.md` (compile definition), finds the table under
`## Failure register` and takes rows with status `open`: columns ID, Shell, Step, Observed, Owner feature, Status.

### Document (`docs/round3/evaluation/keyboard-journey.md`)

Sections: Status; How to run; Step catalogue; Automated result (evidence class automated, source revision, counts);
Failure register; Owner checks (pending); Owner record form; Automated evidence relied on (incl. Axe.Windows scan,
automated); Limitations; Forbidden claims; Evidence status.

### Checker (`scripts/keyboard_journey_check.py`)

Checks: required sections; catalogue IDs KJ-01..KJ-21 unique; every register row has 6 fields, a catalogue step, shell
`classic` or `studio2`, an `MG-NNN` owner feature, status `open` or `closed`; every result row names an evidence class;
owner checks KB1, NR1..NR5, HC1..HC3, FP1 present and `pending` (or `performed (see records/<file>)` with an existing
record file); forbidden claims (reuse the MG-540 list) outside the Forbidden claims section; no user-profile paths.
`--self-test` plants one defect per class in a temporary copy. CTest: `governance.keyboard_journey`,
`governance.keyboard_journey_negative`.

## Project Structure

```text
specs/568-mg-568-accessibility-usability-test/  spec, plan, research, data-model, contracts/, quickstart, tasks
tests/gui/test_keyboard_journey.cpp            new Qt test (RUN_SERIAL)
tests/CMakeLists.txt                           register the test and the two governance checks
scripts/keyboard_journey_check.py              checker with --self-test
docs/round3/evaluation/keyboard-journey.md     journey, register, owner checks, record form
docs/round3/evaluation/protocol.md             link only (W7)
docs/round3/evaluation/records/README.md       KB record naming
.autonomy/evidence/MG-568/                     red phase, reports, logs
```

## Complexity Tracking

None.
