# Implementation Plan: The result check wants an interval only where one exists

**Branch**: `feat/mg-3453-3487-small` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

`mg_evidence selfcheck` (tools/evidence/selfcheck.cpp, post phase) fails `results_complete` for every ran result
without `primary.interval` or `primary.mde`. Census, check and by_construction results have neither by design. The
fix reads the result file's `weight` and skips the two demands for those three weights only. Tests extend
`evidence.r7_selfcheck` (tests/evidence/registry/selfcheck.cmake) with C++-only cases on the real E35 fixture, and keep
the Python-oracle equivalence case for "result without MDE" by planting it on a contrast-weight result.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); CMake script test driver
**Primary Dependencies**: mg_evidence (tools/evidence), mg::Json
**Storage**: run folders (summary.json, <entry>/result.json); read only
**Testing**: CTest `evidence.r7_selfcheck`
**Target Platform**: Windows x64 of record; Linux and macOS development
**Project Type**: command-line evidence tool
**Performance Goals**: unchanged (one extra JSON member read per result)
**Constraints**: Qt-free (mg_evidence links no Qt); offline; stored run folders never written
**Scale/Scope**: one condition in one function; one test driver; evidence table over 48 stored records

## Constitution Check

- I Native toolchains: C++ and CMake only; no new Python. PASS
- II Offline, deterministic: the check reads files only. PASS
- V Proportionate verification: targeted test `evidence.r7_selfcheck`; product guards not needed (no CMake change,
  the test driver is a .cmake script under tests/, so the product guard preset is run as rule 2(c) asks). PASS
- VI Honest quality: the exemption mirrors the frozen claim-table rule (census, check, by_construction never move a
  status); non-exempt results keep both demands. PASS
- VII Provenance: stored run folders in MidiGenesis-out are read and hashed, never written or committed. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3478-mg-3478-selfcheck-interval-rule/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/results-complete.md
├── checklists/requirements.md, checklists/review.md
└── evidence/stored-verdicts.md
```

### Source Code (repository root)

```text
tools/evidence/selfcheck.cpp            results_complete: weight-aware interval/MDE demand
tests/evidence/registry/oracle.py       planted "result without MDE" case set to weight contrast (keeps equivalence)
tests/evidence/registry/selfcheck.cmake C++-only cases: 3 exempt weights pass, contrast and no weight fail
```

**Structure Decision**: edit in place; no new files outside the spec folder.

## Complexity Tracking

None.
