# Implementation Plan: The check against the brief reads whole words, like the rest of the program

**Branch**: `feat/mg-4254-adherence-whole-words` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4254-mg-4254-adherence-reads-whole-words/spec.md`

## Summary

The adherence brief reader compiles a prompt with the reading the brief names: a new optional `reading` mark
(2..newest), absent = 1, exactly as the song brief's MG-3948 mark. The two places that build a brief from a text typed
now (`adherence --prompt`, the studio adherence card) set the mark to the newest reading. The report's prompt object
names the reading and, for an unmarked brief whose readings differ, a `reading_note` built from the existing
`ai::earlierReadingDifferences`. The brief-target path carries the reading through and names it as `brief_reading`.
Base: fix/brief-faults ac0b4c1225 (MG-4134 and MG-4136, reading 3).

## Technical Context

**Language/Version**: C++20 (MSVC 2022 primary; GCC/Clang dev), CMake presets
**Primary Dependencies**: mg_core only (src/analysis, src/ai prompt compiler); Qt only in the studio card's caller
**Storage**: brief files and objects (JSON `midigenesis.brief/1`); no new files
**Testing**: one new core check program (mg_core_tests) and one CLI CMake script driver, each with planted faults
**Target Platform**: Windows x64 of record; Linux and macOS dev
**Project Type**: library + CLI + MCP + studio
**Performance Goals**: one extra prompt compile only for unmarked briefs with a prompt (the note), negligible
**Constraints**: mg_core stays Qt-free; every unmarked brief keeps its items, scores and asks (FR-006); offline
**Scale/Scope**: about 6 source files, 2 tests, docs, MCP schema, interface index

## Constitution Check

- I Native toolchains: no new tool or dependency. Pass.
- II Local-first, deterministic core: the reader stays in mg_core, offline and deterministic. Pass.
- III Modular engines: no engine change. Pass.
- IV Verified MIDI correctness: no MIDI change. Pass.
- V Proportionate, honest verification: each AC gets a user-way test (CLI) and a planted fault. Pass.
- VI Honest quality: the report names the reading it used; no recorded result changes. Pass.
- VII Provenance and privacy: no new data leaves the machine; made-up sentences only. Pass.
- Frozen records: stored briefs keep reading 1 (lead's rule, 23 December). Pass.

Re-check after design: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/4254-mg-4254-adherence-reads-whole-words/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/brief-reading.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/analysis/brief_adherence.h   AdherenceBrief.reading, readingNote; AdherenceTargets.reading
src/analysis/adherence/brief_parse.cpp            the mark, compile with it, report reading and reading_note
src/analysis/adherence/adherence_instrument.cpp   brief_reading beside brief_source (prompt briefs only)
src/cli/adherence_cli.cpp                         --prompt: the newest reading
src/shell/adherence_card.cpp                      typed description: the newest reading
src/mcp/tools/evaluation_tools.cpp                brief schema lists `reading`
tests/core_standalone/adherence_reading_check.cpp new (modes reading, stored, planted)
tests/cli/adherence_reading.cmake                 new (--prompt, --brief with and without the mark, refusals)
tests/fixtures/adherence_reading/                 made-up song and brief files
docs/cli/README.md, generated interface index
```

**Structure Decision**: the change stays in the existing adherence reader; no new module.

## Complexity Tracking

None.
