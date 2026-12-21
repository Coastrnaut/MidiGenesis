# Implementation Plan: A song from a brief names the words it did not use

**Branch**: `feat/g-task-runs` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3110-mg-3110-c-e-idea-0029/spec.md`

## Summary

A new function reads the brief's text, blanks out words and compares what the prompt reader still finds. Words without
effect that the reader does not know are returned in order. `midigenesis_ws compose --brief` prints them in one note line
and as `unused_words` in the JSON output.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: the prompt reader (MG-064), the brief (MG-447), the request from a brief (MG-1399)

**Storage**: none

**Testing**: CTest `backlog.mg_3110.ac01_unused_words` (library) and `cli.compose_unused_words` (command line)

**Target Platform**: Windows, Linux, macOS

**Project Type**: library and command line

**Performance Goals**: the longest brief in 5 seconds (SC-003)

**Constraints**: mg_core stays Qt-free; the song and the output of a brief without unused words are byte-identical

**Scale/Scope**: one function, one note

## Constitution Check

- **I Native toolchains**: C++ and CMake. PASS.
- **II Local-first, deterministic core**: same brief, same words; the song is untouched. PASS.
- **III Safe optional integrations**: offline. PASS.
- **IV MIDI correctness**: untouched. PASS.
- **V Proportionate, honest verification**: pairs of briefs and planted composers. PASS.
- **VI No unsupported claims**: the note removes a silent claim. PASS.
- **VII Privacy**: words are printed only. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3110-mg-3110-c-e-idea-0029/
|-- spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
|-- contracts/unused-words.md
|-- checklists/requirements.md, checklists/notice.md
`-- evidence/run.md
```

### Source Code (repository root)

```text
include/midigenesis/composer/brief.h               unusedBriefWords
src/composer/brief.cpp                             the function
src/cli_ws/ws_cli.cpp                              the note and unused_words
docs/cli/README.md                                 the note
tests/core_standalone/unused_brief_words_check.cpp library check, planted composers
tests/cli/compose_unused_words.cmake               command line check
tests/task_runs.cmake                              registration
```

**Structure Decision**: the function sits beside `requestFromBrief`, because the two must agree on what wins over the text.
