# Implementation Plan: Locked notes stay unchanged across a metre change with held notes

**Branch**: `feat/g-checks-2` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3473-mg-3473-lock-metre-sustain/spec.md`

## Summary

A check program builds the fixture song in memory, commits a regeneration and a hand move over the metre change through the
workspace, tries the forbidden edits, and saves the versions as MIDI. A CMake driver reads the files with the independent reader of
MG-1037 and compares them with a hand-written table of protected notes. A planted file proves the comparison.

## Technical Context

**Language/Version**: C++20, CMake

**Primary Dependencies**: mg_core (Qt-free); `mg_oracle_smf` (shares no code with the product)

**Storage**: temporary MIDI files in the build folder

**Testing**: CTest `core.lock_metre_sustain`

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: desktop application plus CLI

**Performance Goals**: under 10 s

**Constraints**: offline; no product change unless a lock is broken

**Scale/Scope**: one song of 9 bars and 5 tracks, 8 protected notes

## Constitution Check

- **I Native toolchains**: C++ and CMake only. PASS.
- **II Local-first, deterministic core**: seeded and offline, no Qt. PASS.
- **III Safe optional integrations**: no provider. PASS.
- **IV MIDI correctness**: checked with an independent reader. PASS.
- **V Proportionate, honest verification**: a planted fault proves the comparison. PASS.
- **VI No unsupported claims**: the claim is limited to the two edit kinds of the spec. PASS.
- **VII Privacy**: made-up notes only. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3473-mg-3473-lock-metre-sustain/
|-- spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
|-- checklists/requirements.md, checklists/locks.md
`-- evidence/results.md   (written when the tests have run)
```

### Source Code (repository root)

```text
tests/core_standalone/lock_metre_check.cpp               fixture, edits, refusals, files
tests/core_standalone/lock_metre/protected.txt           hand-written table of protected notes
tests/core_standalone/lock_metre/LockMetreOracle.cmake   reads the files, compares, names differences
tests/regen_scope.cmake                                  registers the program and the test
```

**Structure Decision**: beside the scoped-regeneration checks (MG-1059), which use the same reader.
