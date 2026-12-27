# Implementation Plan: "Save & close" in Run controls really closes (MG-4405)

**Branch**: `fix/studio-kept-answers` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

## Summary

1. `SessionControls::saveAndClose` pauses the run and records what is open, as before. Its checkpoint gets the reason "stage" instead of
   "close", and it carries the typed text that the newest checkpoint of the same version keeps.
2. The studio shell connects the bar's `closeRequested` to the window's own `close()`, after the press has ended. The window's closing
   writes the record of a normal close (MG-345).
3. When the window stays open, the bar says so (`closeRefused`).

## Technical Context

**Language/Version**: C++20; src/orchestration (Qt-free) and src/gui (Qt 6 Widgets).
**Primary Dependencies**: none new.
**Storage**: no new record and no new field; one checkpoint has another reason.
**Testing**: tests/gui/test_save_and_close_closes.cpp (the studio window, its Run controls tab, the button, the closing question);
tests/core_standalone/session_controls_check.cpp for the record.
**Target Platform**: Windows, Linux, macOS.
**Performance Goals**: none; one more read per press.
**Constraints**: the bar lives in the window that closes, so the close runs after the button's own signal has returned.
**Scale/Scope**: one button.

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| Durable workspace | typed text isn't hidden; the record of a normal close is true | PASS |
| Person decides | the window's questions stay; the run waits for Resume | PASS |
| No automatic resend | nothing is sent by the button | PASS |
| Qt-free core | the core change uses no Qt | PASS |
| Verification | red first through planted faults equal to the code before; one per behaviour | PASS |

Post-design re-check: PASS.

## Project Structure

```text
specs/4405-mg-4405-save-and-close-closes/
  spec.md plan.md research.md data-model.md quickstart.md contracts/save-and-close.md checklists/ tasks.md
specs/459-mg-459-session-controls/amendments/001.md
src/orchestration/session_controls.cpp
src/gui/session_controls_bar.h/.cpp, src/gui/studio_shell.cpp
tests/core_standalone/session_controls_check.cpp, tests/gui/test_session_controls_bar.cpp
tests/gui/test_save_and_close_closes.cpp, tests/qt/CMakeLists.txt
docs/guides/ai-composer.md
```

**Structure Decision**: the window owns the closing, so the bar only asks for it.

## Complexity Tracking

None.
