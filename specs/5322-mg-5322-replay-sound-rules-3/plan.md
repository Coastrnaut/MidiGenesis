# Implementation Plan: A song made with sound rules 3 replays under rules 3

**Branch**: `feat/g17-replay-velocity` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5322-mg-5322-replay-sound-rules-3/spec.md`

## Summary

The compiler writes the mark `mgl.sound_rules` as "2" or "3". The replay of a history turns every mark into rules 2
(`src/mgl/replay.cpp`, `storedCompile`). One small function reads the mark (3 for "3", 2 for any other text, 1 without a mark).
The replay of a history and `studio reproduce` both use it.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Apple Clang)

**Primary Dependencies**: none new

**Storage**: read only; the song and its mark are unchanged

**Testing**: CTest: `song_replay_check` (in `mg_core_tests`) and `archive_check_check` (in `mg_qt_tests`)

**Target Platform**: Windows x64 (of record), Linux x64, macOS arm64

**Project Type**: C++ library with a command line and a Qt program

**Performance Goals**: none; one text comparison per replayed version

**Constraints**: `mg_core` stays Qt-free; offline; no stored song, golden song or fixture hash changes

**Scale/Scope**: two source files, one header, two test files and their registration

## Constitution Check

| Principle | Check |
|---|---|
| I Native toolchains | No platform code. |
| II Offline, deterministic core | The change is in the Qt-free core. The notes that a compile gives for a plan, seed and rule number are the same. |
| III Safe optional integrations | No provider, no network, no spend. |
| IV Verified MIDI | The replay compares whole files as before. The tests plant a real change and expect it to be named. |
| V Honest verification | Tests first. They fail on the code before the repair; the logs of the gate are the evidence. |
| VI No unsupported claims | The report's text is unchanged. |
| VII Privacy and licence | Nothing stored, nothing sent, made-up songs only. |

No violation, before and after the design.

## Design by FR

- **FR-001, FR-005**: a new function `soundRulesOfSong(metadata)` beside `storedCompile` in the replay header. `storedCompile` and
  the plan branch of `studio reproduce` call it.
- **FR-002, FR-003**: no change in the history replay or the archive check: both already pass the stored number on, and
  already stop at the earliest version that differs.
- **FR-004**: "2" and no mark give the same numbers as before.
- **FR-006**: no writer is touched.

## Project Structure

### Documentation (this feature)

```text
specs/5322-mg-5322-replay-sound-rules-3/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, converge.md
├── contracts/sound-rules-mark.md
└── checklists/requirements.md, checklists/replay.md
```

### Source Code (repository root)

```text
include/midigenesis/mgl/replay.h                 soundRulesOfSong, declared
src/mgl/replay.cpp                               soundRulesOfSong, used by storedCompile
src/cli/studio/studio_reproduce.cpp              uses soundRulesOfSong
tests/cli/studio/reports/song_replay_check.cpp   mode sound_rules
tests/cli/studio/reports/reports.cmake           backlog.mg_5322.ac01_sound_rules_replayed
tests/core/r6_archive/archive_check_check.cpp    mode sound_rules
tests/core/CMakeLists.txt                        backlog.mg_5322.ac01_check_archive
```

**Structure Decision**: the two existing test programs get one mode each; no new program.

## Notes

`mg_ledger bind` was not run: this branch may not build, so there is no `mg_ledger`. The ledger entry already names this folder.

## Complexity Tracking

None.
