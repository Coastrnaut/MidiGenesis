# Implementation Plan: Small messages that report less than happened (MG-4264)

**Branch**: `fix/mg-4262-4264-album-truth` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4264-mg-4264-small-false-success-messages/spec.md`

## Summary

In each of the five places the program already knows what is missing, or can read it from what it has: the MIDI reader counts the tracks that it
does not read, the song builder knows which part sounds in which section, one function lists the unused words of a request, the fill never changes
the plan, and the score reader sees the list of parts. Each place gets its message. Nothing that the commands make changes.

## Technical Context

**Language/Version**: C++20 (MSVC, presets windows-msvc-ninja)

**Primary Dependencies**: mg_core only; `composer::unusedBriefWords` (MG-3110) as it is, its sentence moved beside it

**Storage**: none; no stored format changes

**Testing**: one CLI script on the person's way for the five messages, with a small writer program for the MIDI files that CMake cannot write; the
existing tests of the five places

**Target Platform**: Windows x64 is of record; Linux and macOS build the same code

**Project Type**: core library and CLI

**Performance Goals**: no measurable cost; the names of left-out tracks are read only when the file has some, within the reader's event limit

**Constraints**: replies without such a case stay byte for byte the same; Qt-free core; offline

**Scale/Scope**: eight source files with a few lines each, one new test script, one small test writer

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- I, native toolchains and Qt-free core: all rules are in the core. PASS
- II and III, offline by default, safe integrations: no connection, no provider. PASS
- V, proportionate and honest verification: one test for each message on the way a person uses it; planted faults. PASS
- VI, no unsupported claims: this feature removes silence about missing music. PASS
- VII, privacy: a message has only names from the person's own file or request. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4264-mg-4264-small-false-success-messages/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/messages.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/midi/smf.h, src/midi/smf.cpp                           names of the tracks that were not read, and one sentence about them
src/midi/song_open.cpp                                                     the names in the message that exists (the import passes it on)
src/mgl/chart_import.cpp, src/cli/main.cpp                                 the loss in the chart report, and the warning
src/cli/studio/studio_album_export.cpp                                     the warning when a song file is added to an album
src/arrange/song_from_source.cpp                                           listed parts without a note
src/cli/studio/studio_song.cpp                                             unused words
src/cli/mgl_cli.cpp                                                        the sentence about the plan file
src/export/musicxml_import.cpp, include/midigenesis/export/musicxml_import.h   a part without music
src/composer/brief.cpp, src/cli_ws/ws_cli.cpp                              the sentence about unused words, shared by both commands
tests/cli/small_messages.cmake, tests/core_standalone/song_open_check.cpp  the test, and its MIDI files with the edge cases of the reader
docs/cli/README.md, docs/mgl/README.md, tests/resources/generated/reference/cli/   the five messages
```

**Structure Decision**: each message is made where the fact is known, so every command that uses the same part of the program says it too.

## Complexity Tracking

No departure from the constitution.
