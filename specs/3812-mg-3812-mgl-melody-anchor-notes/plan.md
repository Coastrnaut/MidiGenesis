# Implementation Plan: Anchor notes in an MGL track section

**Branch**: `feat/g-mgl-anchors` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3812-mg-3812-mgl-melody-anchor-notes/spec.md`

## Summary

`IN <SECTION> { ANCHOR <pitch> AT BAR <n> [BEAT <b>] LENGTH <duration> [VELOCITY <v>] }` is read, checked and written like the `CC` item of
the same block (MG-1465). The checks run with the other plan rules, so `mgl validate` refuses a bad anchor before anything is made. The
compiler plays such a section with the anchored search of MG-1537 in place of the engine or theme, beside the branches for engines and
themes, so none of the steps that reshape engine notes sees it.

## Technical Context

**Language/Version**: C++20, MSVC, CMake presets

**Primary Dependencies**: none new

**Storage**: the plan only; the song stores no new record

**Testing**: CTest `backlog.cap_0180.mgl_anchor_notes_kept` (one program, all cases) and the existing language, corpus and compiler suites

**Target Platform**: every platform of the core

**Project Type**: library and command line

**Performance Goals**: one search per anchored section; other plans pay one empty-list check per cell

**Constraints**: unchanged songs without anchors; the word ANCHOR stays usable as a name; no change to a prompt text except the revision and
hash line of the schema

**Scale/Scope**: one item in one block; grammar revision 8, schema revision 10; at most 64 anchors per block

## Constitution Check

- I Native toolchains: C++20, CMake; no platform code. Pass.
- II Local, offline, deterministic core: the search draws from a stream named after track and section. Pass.
- III Modular engines: the language calls the existing generator entry point. Pass.
- Preserved fixtures: additive revision under the lead's instruction of 2026-12-21; earlier corpus entries stay. Pass.
- After the design: unchanged, pass.

## Project Structure

```text
specs/3812-mg-3812-mgl-melody-anchor-notes/
  spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md  contracts/anchor.md  checklists/
include/midigenesis/mgl/{ast,arrangement,grammar_export,schema}.h
src/mgl/{parser,format,ast_json,schema,grammar_export,grammar_fuzz,coverage}.cpp    the item in both forms
src/mgl/{semantic,arrangement}.cpp                                                  the refusals; the cell that carries the anchors
src/mgl/compiler.cpp                                                                the anchored cell
src/mgl/{authored_leads,engine_coverage,fill,theme_isolation,transaction,directives}.cpp   places that ask what a section plays
docs/mgl/, resources/, tests/resources/generated/reference/mgl/, tests/r6/mgl/versions*/   language records, made by their generators
tests/core_standalone/mgl_anchor_notes_check.cpp, tests/fixtures/mgl/mg3812/, tests/mgl/CMakeLists.txt
```

**Structure Decision**: a third kind of cell beside engine and theme, because the engine branch thins, varies and re-pitches its notes.

## Complexity Tracking

None.
