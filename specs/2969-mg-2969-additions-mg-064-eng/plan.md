# Implementation Plan: MG-2969 Prompt key kept, conflicts flagged and announced on generate

**Branch**: `feat/r7-g046-mgl` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2969-mg-2969-additions-mg-064-eng/spec.md`

## Summary

`midigenesis generate --prompt` already keeps the first stated key, announces key, tempo, metre, length and preset, and
stores the key and tempo lines as project metadata `promptKey` and `promptTempo`; none of the storage was asserted and the
prompt compiler's conflicts (`ConstraintSet::conflicts`) were never printed. This feature prints one `conflict: <text>`
line per conflict right after the prompt preset line, stores them as `promptConflicts` with `--project`, and adds two CLI
tests that assert printing, storage and byte-identical MIDI.

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang dev platforms)

**Primary Dependencies**: mg_core prompt compiler (`ai::compilePrompt`, `ai::applyTempoWords`), CLI `cmdGenerate`; no Qt in core

**Storage**: the `.mgproj` JSON project's `metadata` object (string values), written by `saveProject`

**Testing**: CTest; a `cmake -P` script runs the CLI and reads the project with `string(JSON)`

**Target Platform**: Windows x64 (record), Linux and macOS (dev)

**Project Type**: CLI + Qt-free core library

**Performance Goals**: none beyond the existing generate time (one extra loop over at most a handful of strings)

**Constraints**: offline; prompts without conflicts keep their printed bytes; MIDI bytes unchanged; no golden changes

**Scale/Scope**: one function in src/cli/main.cpp, one test script, two test registrations

## Constitution Check

- I Native toolchains: no new tool or language. PASS
- II Offline deterministic core: no provider, no network; output deterministic. PASS
- III Modular engines: no engine change. PASS
- IV Verified MIDI correctness: MIDI bytes asserted identical across runs and with or without `--project`. PASS
- V Proportionate verification: two targeted CLI tests plus a planted fault. PASS
- VI Honest quality: no musical quality claimed. PASS
- VII Provenance/privacy: the project stores only the prompt-derived announcement lines it already stored, plus conflict lines from the same prompt. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2969-mg-2969-additions-mg-064-eng/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/generate-conflict-lines.md
└── tasks.md
```

### Source Code (repository root)

```text
src/cli/main.cpp                                   # cmdGenerate: conflict lines + promptConflicts
tests/cli/prompt/mg2969_prompt_conflicts.cmake     # new test script (both tests, MODE=lines|project)
tests/cli/CMakeLists.txt                           # two add_test registrations
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # rows if the core filter drops the tests
```

**Structure Decision**: CLI-only change; the prompt compiler in mg_core is not changed.

## Complexity Tracking

None.
