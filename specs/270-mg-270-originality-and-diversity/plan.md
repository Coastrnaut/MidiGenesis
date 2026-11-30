# Implementation Plan: MG-270 Originality and diversity

**Branch**: `worktree-agent-ae7e36af59a69472a` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/analysis/diversity.h` and Qt-free `src/analysis/diversity.cpp`: an invariant
melodic-rhythmic fingerprint (units of four (interval, IOI-ratio class) steps per pitched-track skyline, kept
as explicit token tuples, no hashing, so the oracle compares exact units), pairwise comparison with located
matches, and batch analysis (duplicate rate, nearest-neighbor distances, coverage of references after
Naeem et al. 2020) with provenance checks and a fixed no-legal-conclusion disclaimer. Batch measures are not
single-piece metrics, so the registry (110) is unchanged. `metric_tool diversity` prints the batch report over
the reference fixtures plus two derived variants for the oracle.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Python 3 stdlib oracle

**Primary Dependencies**: mg_core only (`Composition`, `Track`, `Note`; `Result`)

**Storage**: none (references are passed in memory)

**Testing**: QtTest `test_diversity`; `oracle.metric_families` (new diversity section); `core.metric_baseline`; `benchmark.round1_baseline`; existing originality tests (MG-085) unchanged

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: fingerprint O(notes log notes); batch O(N^2 x units) for N <= a few hundred; reference fixture batch < 1 s Debug

**Constraints**: deterministic; no network; no corpus; no legal verdicts; baseline byte-identical

**Scale/Scope**: new API; 0 registry metrics

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: in-memory references only; no fetch |
| III Modular engines | Pass: separate analysis unit; MG-085 code untouched |
| IV MIDI correctness | Not affected |
| V Test-first | Pass: red build to `.autonomy/evidence/MG-270/red-phase-build.log`; oracle extension |
| VI Honest quality | Pass: similarity measurements with disclaimer; no originality or infringement claims |
| VII Provenance | Pass: synthetic original fixtures; provenance gate on references; sources cited as concepts |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/analysis/diversity.h   # new: FingerprintUnit, InvariantFingerprint, invariantFingerprint, compareFingerprints, DiversityOptions, ReferencePiece, BatchDiversityReport, analyzeBatchDiversity
src/analysis/diversity.cpp                 # new
tests/unit/test_diversity.cpp              # new: synthetic overlap, batch, coverage, provenance, unknowns
tests/tools/metric_tool.cpp                # + `diversity` command (additive)
tests/oracles/metric_family_oracle.py      # + diversity section
docs/metrics/round2-families.md            # + section (no registry change)
```

## Complexity Tracking

None.
