# Implementation Plan: Album bible call

**Branch**: `feat/g-album-stage` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3825-mg-3825-album-bible-call/spec.md`

## Summary

Two studio commands, `album bible` and `album opinion`. Without an approval code each shows what it would send. With the code it makes
one call through the program's existing consent, budget and one-call pipeline. A core file builds the two texts, reads the two reply
forms and keeps the opinions as events beside the album.

## Technical Context

**Language/Version**: C++20, CMake

**Primary Dependencies**: album schema and album store; the studio's provider pipeline (mock and replay)

**Storage**: a new album revision for a bible; an event `album.opinion` for an opinion

**Testing**: CTest, the studio commands in one process on an album in memory with mock scripts

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: library plus two commands

**Performance Goals**: none beyond the pipeline's own

**Constraints**: no Qt, no network; one call per approval; no new way to a real model

**Scale/Scope**: one core file, one command file, one test program

## Constitution Check

- **I Native toolchains**: C++ and CMake only. PASS.
- **II Local-first, deterministic core**: nothing is sent without a chosen receiver; both receivers run in the process. PASS.
- **III Safe optional integrations**: consent, budget, one call, no retry, no switch and no fallback are those of the existing pipeline. PASS.
- **IV MIDI correctness**: no notes are read or written. PASS.
- **V Proportionate, honest verification**: one named test; both planted faults are run before a task is ticked. PASS.
- **VI No unsupported claims**: answers are marked as coming from a mock or a replay. PASS.
- **VII Privacy and provenance**: the text holds title, concept, bible and the person's request only, and is shown first. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3825-mg-3825-album-bible-call/
|-- spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
|-- contracts/album-bible-call.md
`-- checklists/requirements.md, checklists/calls.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/album_bible_call.h   request texts, reply rules, approval code, stored opinions
src/workspace/album_bible_call.cpp                 the same
src/cli/studio/studio_album_bible.cpp              `album bible` and `album opinion`
src/cli/studio/studio_core.h, studio_core.cpp      registration; the option --approval
src/cli/studio/studio_commands.cpp                 registration
tests/cli/studio/reports/album_bible_call_check.cpp  the test
docs/cli/README.md                                 one section
```

**Structure Decision**: the call itself stays in the existing pipeline; the new files hold only what is special to the album.
