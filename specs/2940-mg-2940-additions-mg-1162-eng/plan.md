# Implementation Plan: MG-2940 reproduction leg records v2

**Branch**: `feat/r7-g056-evaluation` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2940-mg-2940-additions-mg-1162-eng/spec.md`

## Summary

`mg_evidence reproduce label` accepts a version-2 leg input and writes a version-2 record with a plain explanation, the
engine and model versions, the regeneration seed, a render kind, the leg's tolerance and (when not run) the reason. The
protocol file gains an optional tolerance column; a `none` tolerance turns a within-tolerance leg into `failed`.
Version-1 behaviour and records are unchanged.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: mg_evidence tool sources (canonical JSON, file and git helpers), CMake -P test driver

**Storage**: JSON records and a TSV protocol file

**Testing**: CTest `evidence.reproduce_labels` (planted case table in tests/evidence/reproduce_labels/README.md)

**Target Platform**: Windows x64 (record), Linux and macOS CI

**Project Type**: command-line evidence tool beside the desktop application

**Performance Goals**: each case under a second

**Constraints**: offline; version-1 records byte-identical; no new 64-digit hex values in planted files

**Scale/Scope**: about 120 lines in reproduce_label.cpp, one schema, about 12 planted cases

## Constitution Check

- I Native toolchains: Ninja agent preset; no Qt in mg_evidence. PASS
- II Local-first, deterministic: offline; two runs byte-equal. PASS
- III Modular engines: none touched. PASS
- IV MIDI correctness: no MIDI change. PASS
- V Proportionate verification: planted cases plus three planted faults. PASS
- VI Honest quality: the explanation never calls a fresh take a reproduction; refusals instead of invented values. PASS
- VII Provenance/licence: engine/model version and seed recorded. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2940-mg-2940-additions-mg-1162-eng/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/reproduce-label-v2.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/evidence/reproduce_label.cpp              # v2 input/record, tolerance column and rule, explanation
tools/evidence/reproduce_label.h                # header comment
tools/evidence/record-schemas.json              # evidence-reproduce-leg-v2.schema.json
tests/ai/boundary/free-text-fields.tsv          # row for the new schema
tests/evidence/reproduce_labels.cmake           # per-case protocol override, new count floor
tests/evidence/reproduce_labels/README.md       # new case rows
tests/evidence/reproduce_labels/protocol.tsv    # third column
tests/evidence/reproduce_labels/protocols/      # two-column protocol for the refusal case
tests/evidence/reproduce_labels/legs/v2-*.json, expected/v2-*.json
```

**Structure Decision**: extend the MG-1162 command and its case table; the MG-1162 spec folder is gated and unchanged.

## Complexity Tracking

None.
