# Implementation Plan: Overdub latency offset and one-step overdub/replace keep

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Recording (MG-522, `include/midigenesis/midi/recording.h`, `src/midi/recording.cpp`) gains two Qt-free pieces:
`compensate(take, offsetMs)` moves every captured note earlier by a stated recording offset (0..500 ms, clamped at the
take origin) before `takeToNotes` places it on the tempo map, and `applyTakeMode(...)` keeps a take as overdub (the
existing `applyTake`) or replace (remove the unlocked notes of the armed track that start in the take span, then add
the take) as one mutation of one `Composition`. Because the studio wraps one mutation in one `StudioDocument::apply`
(one undo entry, or one workspace version, `src/gui/midi_recorder.cpp:155`), one keep is one undo step. The studio
control (mode and offset) is the GUI split MG-1636-gui.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: none new; core recording (MG-522), count-in (MG-1573), region locks (MG-443), workspace
service (MG-322/379) in the test only
**Storage**: none new (the offset and mode are recording settings, not song data)
**Testing**: one Qt-free check `tests/core_standalone/overdub_latency_check.cpp` (mg_core_tests), registered in
`tests/playback/CMakeLists.txt` as `backlog.cap_0229.ac01_overdub_latency_compensated`
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: library (core) + GUI split
**Performance Goals**: n/a (a take is at most a few thousand notes; linear passes)
**Constraints**: mg_core Qt-free; offset 0 + overdub is byte-identical to today; no stored field
**Scale/Scope**: about 120 lines of core code and one test (under 3 h)

## Constitution Check

- Qt-free core (Principle I/II): all new code is in `src/midi/recording.cpp`. PASS
- Single durable Song Workspace Service / no competing mutable scores: the keep is still one mutation applied through
  `StudioDocument::apply`, which commits one workspace version when attached. PASS
- Locks: track lock and note locks refuse (`edit.locked`); region locks are checked inside `applyTakeMode` with
  `regionLockViolations(before, after)`, so they hold for both song kinds: workspace songs (also re-checked by the
  commit) and classic `.mgproj` songs (whose hand edits otherwise skip region locks until MG-3928). PASS
- Stored projects replay unchanged: no new field; `applyTake` keeps its behaviour. PASS
- Offline: no network. PASS

## Project Structure

### Documentation (this feature)

```text
specs/1636-mg-1636-song-workspace-musician-persist-part-2-of-2/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/take-mode.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/midi/recording.h          TakeMode, KeepResult, compensate, applyTakeMode, kMaxRecordOffsetMs
src/midi/recording.cpp                        implementations (applyTake unchanged)
tests/core_standalone/overdub_latency_check.cpp   the acceptance check (planted take, replace span, one undo step)
tests/playback/CMakeLists.txt                 registration beside core.midi_recording_standalone
```

GUI split MG-1636-gui (studio window slot, not in this feature): `src/gui/midi_recorder.cpp/.h` (`keep` takes the mode,
`stop` applies the offset and records the stop tick), the transport record settings (offset spin box, overdub/replace
choice), `tests/gui/test_midi_recording.cpp` (one undo entry through the window).

**Structure Decision**: the new functions sit beside `takeToNotes` and `applyTake` in core recording, so the GUI split
only passes values through.

## Complexity Tracking

None.
