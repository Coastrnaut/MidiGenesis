# Implementation Plan: Cadence evidence in the compile result (MG-2639, part 1)

**Branch**: `feat/g-mgl-extends` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

The MGL compiler already finds every cadence point (`cadencePoints`), shapes and checks each pitched ENGINE cell
(`applyCadence`, `cadenceMet`) and warns about cadences declared but not realised. This feature keeps that flow and
records what it saw: per cadence point, the section and phrase, the score bar, the local key of the compiled song at that
bar, the approach and arrival chord spans (as written and spelled), and per track the outcome and the deciding note. A
new `cadenceDecidingNote` returns the note `cadenceMet` judges, and `cadenceMet` is rewritten on top of it with the same
results. The evidence goes into `CompileResult::cadenceEvidence`; `cadenceEvidenceJson` renders it.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core mgl (compiler, directives, harmony) | **Storage**: none
**Testing**: new `tests/core_standalone/mg2639_cadence_evidence_check.cpp`, test `core.mg2639_cadence_evidence`
(mg_core_tests driver); `core.r6_cadence_realised` and `core.r6_tension_realised` must pass unchanged (their pinned
SMF hashes prove the MIDI is byte-identical).
**Target Platform**: Windows x64 of record; Linux/macOS CI | **Project Type**: library
**Constraints**: Qt-free; deterministic; no output byte changes; no new schema literal or CLI option (no interface-index
change) | **Scale/Scope**: 4 source files, 1 test

## Constitution Check

- II Deterministic, Qt-free core: derived from the compile's own data. PASS.
- IV Verified MIDI correctness: MIDI unchanged, pinned by existing hashes. PASS.
- VI Honest claims: outcomes are re-derived from realised notes by the test, not asserted from flags. PASS.
Post-design: PASS.

## Project Structure

```text
include/midigenesis/mgl/directives.h   # cadenceDecidingNote
src/mgl/directives.cpp                 # cadenceDecidingNote; cadenceMet on top of it
include/midigenesis/mgl/compiler.h     # CadenceTrackEvidence, CadenceEvidence, CompileResult::cadenceEvidence, cadenceEvidenceJson
src/mgl/compiler.cpp                   # record evidence; cadenceEvidenceJson
tests/core_standalone/mg2639_cadence_evidence_check.cpp, tests/core/CMakeLists.txt
```

## Complexity Tracking

None.
