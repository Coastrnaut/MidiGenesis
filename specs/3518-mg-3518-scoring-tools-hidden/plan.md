# Implementation Plan: Scoring tools are kept from the writer in a comparison

**Branch**: `feat/mg-3518-3520-scoring-redaction` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3518-mg-3518-scoring-tools-hidden/spec.md`

## Summary

`real_validation fullsong` gets `--comparison yes`: the tool-use arm's window tool set becomes the five read-only score
readers (through the workflow's existing whole-set hook), the tools-only check-draft sentence is dropped, and a check
wrapped around each window's tool loop refuses any scoring or ranking tool (`comparison.scoring_tool`, before anything is
sent). A test-only mock script plants `window_check_draft` to prove the check. Separately, each fullsong window outcome row
gains `stopped_at_tool_limit` (attempts whose tool loop ended at its provider-call limit), recorded by the Qt-free
workflow. Default runs send byte-identical requests (the MG-1127 defaults-identity golden is unchanged).

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), Qt 6 only in the real_validation tool and its Qt tests
**Primary Dependencies**: mg_core orchestration (full-song workflow, records), mg_real_validation (fullsong command)
**Storage**: result.json and the records folder of a fullsong run (existing files; new fields only)
**Testing**: QtTest fullsong suites (tests/qt/fs, mock adapters, no transport), core_standalone fullsong_records_check
**Target Platform**: Windows x64 of record; Linux/macOS CI build the same sources
**Project Type**: CLI tool plus Qt-free library
**Performance Goals**: none new (a name and effect check per window)
**Constraints**: mg_core stays Qt-free; default fullsong requests byte-identical; no provider spend in tests
**Scale/Scope**: one new option, one mock script, one check, one row field

## Constitution Check

- I (native toolchains): Windows MSVC build; no new `_WIN32`; Linux/macOS compile the same code. Pass.
- II (local-first, offline core): the WindowAttempt field and row field live in Qt-free orchestration; no network. Pass.
- III (safe optional integrations): the comparison mode narrows what a provider is offered; consent, budget and no-resend
  paths are unchanged; a refused window sends nothing. Pass.
- V (proportionate verification): mock fullsong runs plus a records check; targeted tests only. Pass.
- VI (honest quality): makes the tool-use comparison fairer; no quality claim is made. Pass.
- VII (provenance): the result records `comparison` and the offered tool names. Pass.

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/3518-mg-3518-scoring-tools-hidden/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/fullsong-comparison.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/full_song_workflow.h   WindowAttempt::stoppedAtToolLimit
src/orchestration/full_song_workflow.cpp                  set it from the tool loop result
src/orchestration/fullsong_records.cpp                    window row field stopped_at_tool_limit
tests/tools/real_validation.cpp                           --comparison, comparison tool set, check, mock script,
                                                          result fields, system text
tests/qt/fs/fsa_route.cpp                                 comparison and planted mock runs, option refusals
tests/core_standalone/fullsong_records_check.cpp          stopped_at_tool_limit rows
```

**Structure Decision**: the comparison logic stays in the real_validation tool (it owns the fullsong options and window
tools); only the attempt bookkeeping goes into the Qt-free workflow.

## Complexity Tracking

None.
