# Implementation Plan: ABC text after the end of a tune is not read as notes

**Branch**: `fix/recheck-import-1` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4063-mg-4063-abc-text-after-tune/spec.md`

## Summary

The ABC reader skips empty lines, so text after a tune is read as music. The reader gets an "after the tune" state: the
first line with only spaces or tabs after `K:` ends the tune; later lines are counted under one left-out kind
("line(s) of text after the tune"), an `X:` among them is still refused as a second tune, and comment and formatting lines
keep their present handling. Tunes with no text after them read as before. One core case and one command-line test.

## Technical Context

**Language/Version**: C++20 (MSVC, the project's toolchain)

**Primary Dependencies**: none new; mg_core only (src/mgl is Qt-free)

**Storage**: N/A (reads one file, writes the plan and the song as today)

**Testing**: mg_core_tests program `note_import_check` (core, existing test backlog.cap_0220.ac01_abc_json_import_via_mgl)
and a new CTest script through `midigenesis mgl import`

**Target Platform**: Windows x64 (record), Linux and macOS (development); no platform code

**Project Type**: library + command line

**Performance Goals**: unchanged (one pass over the text)

**Constraints**: imports without text after the tune give the same plan text (FR-005); offline

**Scale/Scope**: one reader file, one doc paragraph, two tests

## Constitution Check

- I Native toolchains: C++ and CMake only. Pass.
- II Local-first, offline, deterministic core: the change is in mg_core, Qt-free, deterministic. Pass.
- IV Verified MIDI correctness: the change removes notes that never belonged to the tune; the test counts the notes. Pass.
- V Proportionate verification: one core case and one command-line test (the user's way), with a planted fault. Pass.
- VI Honest quality: the report says what was left out instead of hiding it. Pass.
- VII Provenance and licence: test tunes are written for the test (no copied music). Pass.

## Project Structure

### Documentation (this feature)

```text
specs/4063-mg-4063-abc-text-after-tune/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/abc-tune-end.md
└── tasks.md            (made by /speckit-tasks)
```

### Source Code (repository root)

```text
src/mgl/abc_reader.cpp                   read loop (:177-202): end-of-tune state; left-out kind
tests/core_standalone/note_import_check.cpp   new case checkTextAfterTune() in the existing program
tests/cli/mgl_import_abc_end.cmake       new: the user's way through `midigenesis mgl import`
tests/mgl/CMakeLists.txt                 registers cli.mgl_import_abc_text_after_tune
docs/mgl/README.md                       `import` paragraph names the rule and this contract
```

**Structure Decision**: the rule lives where the ABC lines are read; no new file in src.

## Goldens

No committed golden is an ABC import with text after the tune (the import tests write their inputs in the test). The
existing inputs of note_import_check and cli.mgl_import have no empty line after `K:` followed by text, so their plan text
is unchanged (FR-005, SC-002). To be confirmed in tasks T001 by reading those inputs.

## Complexity Tracking

None.
