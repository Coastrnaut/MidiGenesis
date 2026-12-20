# Implementation Plan: Composer view next action matches the song (MG-1684)

**Branch**: `feat/g-studio-window-2` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

Add one transition to the Qt-free first-song journey: `FirstSongFlow::songEmptied()` moves Created or Listened back to
Ready (brief typed) or Empty (no brief); other states are unchanged. The Simple Compose page calls it when the document
changes and its composition has no notes. One offscreen test walks the states in a 1280 x 720 window, compares the
offered button with the journey's next action and the song, and runs the clipping scan in each state.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (page), mg_core (journey) | **Testing**: `mg_studio_tests` slot
`test_composer_next_action::nextActionMatchesState` registered as `backlog.cap_0243.ac02_composer_next_action_matches_state`;
the core journey check `tests/core_standalone/shell_simple_check.cpp` gets the new transition
**Constraints**: journey stays in mg_core (no Qt); no provider, no network (offline creation job)

## Constitution Check

- Qt-free core: `FirstSongFlow` stays in src/shell (mg_core). PASS
- Offline default: the test creates with the built-in offline generator. PASS
- No new control: no capability-map row or inventory change (the existing buttons change state only). PASS

## Project Structure

```text
include/midigenesis/shell/simple.h            # songEmptied()
src/shell/simple.cpp                          # transition
src/gui/simple_compose_page.cpp               # calls it on document change (separate MG-1684 block)
tests/core_standalone/shell_simple_check.cpp  # transition checks
tests/gui/test_composer_next_action.cpp       # new offscreen test
tests/qt/CMakeLists.txt                       # registration
```

See [research.md](research.md), [data-model.md](data-model.md), [contracts/next-action.md](contracts/next-action.md),
[quickstart.md](quickstart.md). Post-design check: PASS.
