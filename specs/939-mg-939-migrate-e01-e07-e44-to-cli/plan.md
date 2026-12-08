# Implementation Plan: Migrate E01, E07 and E44 to the CLI with equivalence proofs

**Branch**: `feat/mg-938-939-migration-wave3` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/939-mg-939-migrate-e01-e07-e44-to-cli/spec.md`

## Summary

E01 (216 lines), E07 (242) and E44 (378) become Python step lists over the old studio calls, plus declared `smf diff`
calls for E01 (events, per compared pair) and E07 (notes with the drop report, per observed unit); each writes
steps.json and calls `mg_evidence entry analyze --entry Exx`. The C++ analyses (e01.cpp, e07.cpp, e44.cpp in
tools/evidence/entries) rebuild every run file byte for byte; E44 uses mg_core's correlation matrix, effective number,
cluster bootstrap and RandomStream. Recorded-plan selection stays the existing loader call in the step lists until G6
moves it (research K5). Equivalence on D/P planted roots and class I hashes; reports equivalence/e01.md, e07.md,
e44.md.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja agent preset); Python 3.12 step lists
**Primary Dependencies**: M1 entry common code, mg_core experiment_stats and core/random.h, MG-909 recording step,
studio `smf diff` (MG-917), `validity matrix --engine-family` (MG-897)
**Storage**: run-folder files
**Testing**: CTest `research.r7_equiv_e01|e07|e44` (shared M3 test program); `research.r6_e01|e07|e44` (old tests,
load path only)
**Target Platform**: Windows x64 runs of record; portable C++
**Project Type**: CLI tooling plus experiment scripts
**Performance Goals**: each bounded run within 900 s; the E44 480-row pinned run on dev songs within its timeout
**Constraints**: byte-identical files; Qt-free; offline; no registered inputs beyond class I hashes; never the holdout
**Scale/Scope**: three step lists of about 80-110 lines; e01.cpp ~300, e07.cpp ~300, e44.cpp ~550 lines

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | pass |
| II Offline, deterministic core | pass: seeded generators, no network |
| III Modular, safe integrations | pass: Qt-free mg_evidence |
| IV Verified MIDI correctness | pass: SMF comparison stays in src/midi (`studio smf diff`) |
| V Test-first, evidence-backed | pass: pinned, T3, refusal, key-presence, equivalence tests |
| VI Honest quality | pass: class I compares hashes only |
| VII Provenance/licence | pass |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/939-mg-939-migrate-e01-e07-e44-to-cli/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/entries-e01-e07-e44.md
└── checklists/requirements.md, review.md
```

### Source Code (repository root)

```text
tools/evidence/entries/e01.cpp, e07.cpp, e44.cpp   # new
tools/evidence/entries/entry.cpp                   # one registration line each
tools/evidence/CMakeLists.txt                      # adds the sources
scripts/experiments/e01/analysis.py, e07/analysis.py, e44/analysis.py   # step lists
tests/evidence/entries/m3/                         # shared M3 tests (MG-938 J7)
tests/r6/e01, e07, e44 test files                  # load path only
docs/lab/engineering/rounds/round7/equivalence/e01.md, e07.md, e44.md
```

**Structure Decision**: as MG-938 J7.

## Complexity Tracking

No constitution violation.
