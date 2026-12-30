# Implementation Plan: Copy, paste and duplicate keep a note's release velocity

**Branch**: `feat/g17-replay-velocity` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5324-mg-5324-copy-keeps-release-velocity/spec.md`

## Summary

A copied note and the new note of an edit get one more value, the release velocity, with 0 for "none". Copy fills it, paste passes
it on, and the edit writes it to the note of the song. All paste modes, duplicate and paste into another song go through these
three places. Section duplicate already copies whole notes; it gets a test.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Apple Clang)

**Primary Dependencies**: none new

**Storage**: unchanged. A note has the ninth stored value only when it has a release velocity (MG-3556)

**Testing**: CTest: `release_velocity_check` (in `mg_core_tests`) and `test_layered_roll_clipboard` (window, offscreen)

**Target Platform**: Windows x64 (of record), Linux x64, macOS arm64

**Project Type**: C++ library with a command line and a Qt program

**Performance Goals**: none; one more number per copied note

**Constraints**: `mg_core` stays Qt-free; no golden song or stored hash changes; no new user-visible text

**Scale/Scope**: two headers, two source files, two test files, one amendment

## Constitution Check

| Principle | Check |
|---|---|
| I Native toolchains | No platform code. |
| II Offline, deterministic core | The change is in the Qt-free core. Edits stay deterministic. |
| III Safe optional integrations | No provider, no network, no spend. |
| IV Verified MIDI | The tests read the note-offs of the exported song. Locks fail closed, as before. |
| V Honest verification | Tests first; they fail on the code before the repair. |
| VI No unsupported claims | No claim about sound: only files and stored values are checked. |
| VII Privacy and licence | The private mark of copied music is untouched. Copied notes stay in memory. |

No violation, before and after the design.

## Design by FR

- **FR-001, FR-002, FR-005**: `ClipNote` (`clipboard.h`) and `NewNote` (`edit.h`) get `releaseVelocity`, last in the struct, 0 when
  not given. `copyNotes` fills it from the note, `pasteEdit` passes it on, and `addCreations` in `edit.cpp` writes it. A caller that
  does not know the field gives 0, which is "none".
- **FR-003**: `src/arrange/section_edit.cpp` copies the whole note. Test only.
- **FR-004, FR-008**: no change in saving and export; both read the note's value. A 0 is not stored.
- **FR-006**: `validateCreate` in `edit.cpp` refuses a value below 0 or above 127 with `pianoroll.create_out_of_range`.
- **FR-007**: undo keeps whole songs, and locks are checked before the notes are added. Tests only.
- **FR-009**: `specs/3556-mg-3556-release-velocity-kept/amendments/001.md`.

## Project Structure

### Documentation (this feature)

```text
specs/5324-mg-5324-copy-keeps-release-velocity/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, converge.md
├── contracts/copied-notes.md
└── checklists/requirements.md, checklists/copy.md
```

### Source Code (repository root)

```text
include/midigenesis/pianoroll/clipboard.h       ClipNote::releaseVelocity
include/midigenesis/pianoroll/edit.h            NewNote::releaseVelocity
src/pianoroll/clipboard.cpp                     copyNotes, pasteEdit
src/pianoroll/edit.cpp                          validateCreate, addCreations
tests/core_standalone/release_velocity_check.cpp
tests/gui/test_layered_roll_clipboard.cpp
specs/3556-mg-3556-release-velocity-kept/amendments/001.md
```

**Structure Decision**: both existing tests are extended, so no registration changes.

## Notes

`mg_ledger bind` was not run: this branch may not build, so there is no `mg_ledger`. The ledger entry already names this folder.

## Complexity Tracking

None.
