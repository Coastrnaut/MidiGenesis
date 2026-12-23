# Implementation Plan: A song exported by MidiGenesis is read back with its own track roles

**Branch**: `fix/mg-4177-import-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4177-mg-4177-import-role-from-own-names/spec.md`

## Summary

The MIDI import gets a role reading version. `program_v1` is today's reading and stays the default of every reader.
`names_v2` reads, for a track with notes and no song mark, the role its file track name says (a role name in any case,
optionally followed by one space, `_` or `-` and 1 to 3 digits), and on channel 10 only drums or percussion. The import
report lists the tracks whose role came from their name. `openSong` passes the reading through and, under `names_v2`,
its bass-by-register step leaves those tracks alone. Only the studio window's import command (File > Import MIDI and the
Develop idea panel, both through `importMidiFileCommand`) asks for `names_v2`, as it asks for the release velocity
(MG-3556); its message adds one sentence naming those tracks. Export, the empty-lane reading, MGL and every other reader
are untouched.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang on Linux and macOS)

**Primary Dependencies**: mg_core (`midi`), the studio window (`mg_gui`); no new library

**Storage**: none; nothing new is stored (FR-012)

**Testing**: one core test in `mg_core_tests` (`core.mg4177_import_roles`, registered in `tests/core/CMakeLists.txt`)
and one offscreen studio window test `test_mg4177_import_roles` (picked up by the `tests/gui/test_*.cpp` glob in
`tests/qt/CMakeLists.txt`)

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: desktop application with a Qt-free core and CLI

**Performance Goals**: one string comparison per imported track

**Constraints**: Qt-free core; `program_v1` output byte for byte unchanged (song and report); no MGL change; no change to
`theory::instrumentForTrack`, export bytes or the MG-3581 empty-lane reading

**Scale/Scope**: 5 source files, 2 new tests, 1 registration

## Constitution Check

- I. Native toolchains: plain C++ and CMake; no new tool. Pass.
- II. Local-first, offline, deterministic core: the reading is a pure function of the file; mg_core gains no Qt. Pass.
- III. Modular engines: the old reading stays the default and callable by name. Pass.
- IV. Verified MIDI correctness: the GUI test exports a song and imports it through File > Import MIDI as a person would.
  Pass.
- V. Proportionate verification: one core test (every role, channel 10, foreign names, marks, planted program-only
  reading, planted default) and one user-path test. Pass.
- VI. Honest, no unsupported claims: the message says which roles came from names; nothing claims a role is right. Pass.
- VII. Provenance and privacy: track names stay on the machine. Pass.

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/4177-mg-4177-import-role-from-own-names/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/role-reading.md     (the reading, the message, and the list of readers with their reading)
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/midi/smf.h           RoleReading, roleReadingName, roleNamedByTrackName; ImportOptions.roleReading; ImportReport.namedRoles
src/midi/smf.cpp                          note-track role (:969) under names_v2; the name rule; the channel 10 rule
include/midigenesis/midi/song_open.h      OpenOptions.roleReading
src/midi/song_open.cpp                    passes the reading; assignBassByRegister skips named-role tracks
src/gui/mainwindow.cpp                    importMidiFileCommand asks for names_v2; the message sentence
tests/core_standalone/mg4177_import_roles_check.cpp   core test (new)
tests/core/CMakeLists.txt                 registration
tests/gui/test_mg4177_import_roles.cpp    offscreen studio window test (new)
```

**Structure Decision**: the reading lives where the role is read (`midi`); the studio window only chooses it.

## Complexity Tracking

No constitution violation.
