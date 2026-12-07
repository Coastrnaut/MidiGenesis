# Implementation Plan: Migrate E03 and E64 to the CLI with equivalence proofs

**Branch**: `feat/mg-938-939-migration-wave3` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/938-mg-938-migrate-e03-e64-to-cli/spec.md`

## Summary

E03 (302 lines) and E64 (284 lines) split into a Python step list and a C++ entry analysis in mg_evidence. The E03 step
list sets each parameter with `studio plan set`, keeps the old export calls, dumps each observed realisation with
`studio smf dump --notes`, writes steps.json and calls `mg_evidence entry analyze --entry E03`. The E64 step list keeps
the old card, export and analyze calls, calls `entry step` for perturbations.json and the writer decision, writes the
identity with `studio smf write` and the perturbations with `studio lab perturb`, then calls `entry analyze --entry
E64`. The C++ reproduces every record byte for byte with mg_core statistics. Equivalence: `mg_evidence equiv` on D/S/P
planted roots, reports in docs/lab/engineering/rounds/round7/equivalence/e03.md and e64.md.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja agent preset); Python 3.12 step lists (`python -I`)
**Primary Dependencies**: mg_evidence_lib and the M1 entry common code (entry.cpp, recorded.cpp), mg_core
experiment_stats (MG-899/901/902), MG-909 recording step, studio `plan set`, `smf dump|write`, `lab perturb`
(MG-917..919)
**Storage**: run-folder files only
**Testing**: CTest `research.r7_equiv_e03`, `research.r7_equiv_e64` (C++ program plus cmake equivalence step);
`research.r6_e03`, `research.r6_e64` (old tests, load path only)
**Target Platform**: Windows x64 for runs of record; portable C++
**Project Type**: CLI tooling plus experiment scripts
**Performance Goals**: each bounded equivalence run within the 900 s CTest timeout
**Constraints**: byte-identical run files; Qt-free mg_evidence; offline; never registered inputs or the holdout
**Scale/Scope**: two step lists of about 90 lines; e03.cpp about 450 lines, e64.cpp about 450 lines

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | pass: existing presets |
| II Offline, deterministic core | pass: no network; seeded generators only; mg_core unchanged |
| III Modular, safe integrations | pass: mg_evidence links mg_core only; Qt-free guard |
| IV Verified MIDI correctness | pass: SMF read/write stays in src/midi via studio commands |
| V Test-first, evidence-backed | pass: pinned, refusal, key-presence and equivalence tests with the code |
| VI Honest quality | pass: S-input estimates never reported; failure paths compared |
| VII Provenance/licence | pass: synthetic and dev fixtures only |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/938-mg-938-migrate-e03-e64-to-cli/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/entry-e03.md, contracts/entry-e64.md
└── checklists/requirements.md, review.md
```

### Source Code (repository root)

```text
tools/evidence/entries/e03.cpp, e64.cpp      # new: constants, steps, analysis
tools/evidence/entries/entry.cpp             # one registration line per entry (M1 shared table)
tools/evidence/CMakeLists.txt                # adds e03.cpp, e64.cpp
scripts/experiments/e03/analysis.py          # step list
scripts/experiments/e64/analysis.py          # step list
tests/evidence/entries/m3/                   # test_m3.cpp (shared by MG-938/939), fixtures, equiv_m3.cmake
tests/r6/e03/test_e03.py, tests/r6/e64/test_e64.py   # load path only
docs/lab/engineering/rounds/round7/equivalence/e03.md, e64.md
```

**Structure Decision**: per research J7, new files under tools/evidence/entries and tests/evidence/entries/m3; shared
files get one-line registrations only.

## Complexity Tracking

No constitution violation.
