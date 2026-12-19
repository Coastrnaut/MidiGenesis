# Implementation Plan: Brief key scored against the key heard in the notes (MG-2040)

**Branch**: `feat/g018-evaluation` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2040-mg-2040-evaluation-harmony-system-measure-part-1-of-2-part-3/spec.md`

## Summary

The MG-084 brief key item (`promptAdherence`, used by `evaluate.adherence` and `studio adherence` through
`briefAdherenceJson`) decides on the declared key. It switches to the shared notes-only key verdict
(`keyVerdictNotesOnly`, MG-1054): satisfied only on status "met". The actual text leads with the estimated key and shows
the declared key as reference. The MCP tool and field descriptions are reworded. Nothing else changes.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: mg_core analysis (key verdict of MG-1054, key estimator of MG-736, unchanged); mg_mcp for the
description strings only

**Storage**: N/A (reports are computed on demand)

**Testing**: Qt-free `mg_core_tests` checks (CTest), existing QtTest unit tests whose expectations encode the old verdict

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: library (mg_core) plus MCP tool description

**Performance Goals**: one extra notes-only verdict per brief check; the estimator already runs in this item, so cost is
unchanged in order

**Constraints**: Qt-free core; deterministic; the seam-frozen key estimator and the CHART are not touched

**Scale/Scope**: one function, two description strings, one new check, four updated test expectations

## Constitution Check

- I Native toolchains: no build change beyond one test registration. Pass.
- II Local-first, deterministic core: pure computation, no clock or network. Pass.
- III Modular engines: no engine change. Pass.
- IV Verified MIDI correctness: no MIDI writing. Pass.
- V Proportionate verification: one planted-failure check (declared = request, notes elsewhere) plus updated existing
  expectations. Pass.
- VI Honest quality: the item reports what the notes show and names the declared key as unused; no quality claim. Pass.
- VII Provenance and license: no data import. Pass.
- Frozen records: key_estimate.cpp and the seam files are untouched; the adherence instrument (MG-668) and the E-records
  do not call the key item. Pass.

## Project Structure

### Documentation (this feature)

```text
specs/2040-mg-2040-evaluation-harmony-system-measure-part-1-of-2-part-3/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/key-item.md
└── tasks.md
```

### Source Code (repository root)

```text
src/analysis/analysis.cpp                      # promptAdherence key item
src/mcp/tools/evaluation_tools.cpp             # two description strings (G017 also edits this file: minimal diff)
tests/core_standalone/requested_key_check.cpp  # new: adherence.requested_vs_estimated_key
tests/adherence.cmake                          # registration
tests/core_standalone/key_not_estimable_check.cpp, tests/unit/test_structure_adherence.cpp,
tests/unit/test_analysis.cpp, tests/core_standalone/brief_adherence_check.cpp   # expectations checked, updated if needed
```

**Structure Decision**: change in place; no new module. The verdict helper already lives in the analysis library.

## Complexity Tracking

None.
