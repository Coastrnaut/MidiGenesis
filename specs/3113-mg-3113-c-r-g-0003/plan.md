# Implementation Plan: Open a finding in the piano roll and return with Alt+Left

**Branch**: `feat/g-checks-2` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3113-mg-3113-c-r-g-0003/spec.md`

## Summary

Enter or a double-click on a row of the Finding audition list opens the finding: the studio window shows its bar in the piano roll.
Just before it moves, the window records the view shown now in the view history of MG-2211, so Alt+Left returns to it.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets

**Primary Dependencies**: view history (MG-2211), finding audition panel (MG-3779, MG-3794)

**Storage**: N/A (the view is saved with the song's view as before, MG-404)

**Testing**: CTest `gui.finding_opens_in_roll` (offscreen, slot `opensInRollAndReturns` of test_finding_audition)

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: desktop application

**Performance Goals**: one scroll, no analysis beyond the list's own refresh

**Constraints**: view only; the song, undo history, selection and playback position are not touched

**Scale/Scope**: one signal, one method of the panel, one method of the studio window, one test

## Constitution Check

- **I Native toolchains**: C++ and Qt Widgets. PASS.
- **II Local-first, deterministic core**: no core change; mg_core stays Qt-free. PASS.
- **III Safe optional integrations**: no provider. PASS.
- **IV MIDI correctness**: no song change. PASS.
- **V Proportionate, honest verification**: the planted fault skips recording the earlier view. PASS.
- **VI No unsupported claims**: no usability claim. PASS.
- **VII Privacy**: nothing stored or sent. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3113-mg-3113-c-r-g-0003/
|-- spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
|-- contracts/open-finding.md
|-- checklists/requirements.md, checklists/view.md
`-- evidence/results.md   (written when the tests have run)
```

### Source Code (repository root)

```text
src/gui/finding_audition_panel.h, .cpp   openSelected() and the signal openRequested
src/gui/studio_shell.h, .cpp             showPlace(): record the view, then show track and bar
tests/gui/test_finding_audition.cpp      slot opensInRollAndReturns
tests/qt/CMakeLists.txt                  registration
```

**Structure Decision**: the panel only says which place to show; the window owns the roll and the view history.
