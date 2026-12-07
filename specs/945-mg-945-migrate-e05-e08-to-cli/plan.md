# Implementation Plan: Migrate E05 and E08 to the CLI with equivalence proofs

**Branch**: `feat/mg-945-946-migration-wave6` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/945-mg-945-migrate-e05-e08-to-cli/spec.md`

## Summary

E05 (256 lines) and E08 (268 lines) become Python step lists over the old studio calls; each writes steps.json (shared
design D2) and calls `mg_evidence entry analyze --entry E05|E08`. The C++ entries (e05.cpp, e08.cpp in
tools/evidence/entries) own the registered constants, the generators and every tally. E05's 18 text-edit rules and the
frozen item draw move to `entry step --entry E05 --step items` (Python's seeded draws through mg_core PyRandom, regex
look-behinds hand-ported), byte-identical to the old generator. E08 keeps its kill-and-recover loop in the step list
(the next call depends on the previous reply); the history scripts and kill moments come from `entry step --entry E08
--step calibration-scripts|history-scripts`, and the analysis rebuilds acceptance, recovery classes, histories.json and
the outcome from recorded replies and recorded clock readings. Equivalence on S (development songs under the R6-004
names, shifted draw seeds) and P (planted replies, the simulated store, replay of recorded real-studio replies);
reports equivalence/e05.md and e08.md.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja agent preset); Python 3.12 step lists
**Primary Dependencies**: M1 entry common code (tools/evidence/entries/entry.*, recorded.*, pyjson.*), mg_core
experiment_stats (wilson, binomialExact, binomialMde, ruleOfThree), mg_core PyRandom (include/midigenesis/analysis/
py_random.h), MG-909 recording step, MG-907 `mg_evidence equiv`
**Storage**: run-folder files
**Testing**: CTest `research.r7_equiv_e05|e08` and their `_failing_verdict` guards (shared M6 test program with
MG-946); `research.r6_e05|e08` (old tests, load path only)
**Target Platform**: Windows x64 runs of record; portable C++ (no `_WIN32` outside seams)
**Project Type**: CLI tooling plus experiment scripts
**Performance Goals**: each bounded equivalence run within 900 s (ctest `--timeout 900`)
**Constraints**: byte-identical files; Qt-free; offline, no provider or paid call; no registered inputs; never the
holdout or its backup (searches prune out/r6-holdout first); no attribution lines or home paths in committed files
**Scale/Scope**: two step lists of about 70-115 lines; e05.cpp ~450 lines (18 rules), e08.cpp ~350 lines

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | pass: MSVC/CMake presets, no MinGW |
| II Offline, deterministic core | pass: seeded Python-compatible generator, no network, no provider |
| III Modular, safe integrations | pass: mg_evidence links mg_core only; mg_core stays Qt-free (no core change planned) |
| IV Verified MIDI correctness | pass: no SMF logic moves |
| V Test-first, evidence-backed | pass: pinned, refusal, override, key-presence, raise-class, failing-verdict and equivalence tests |
| VI Honest quality | pass: S estimates never reported |
| VII Provenance/licence | pass: no copied music; MIT kept |

Post-design re-check: pass (no new dependency).

## Project Structure

### Documentation (this feature)

```text
specs/945-mg-945-migrate-e05-e08-to-cli/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/entries-e05-e08.md
└── checklists/requirements.md, review.md
```

### Source Code (repository root)

```text
tools/evidence/entries/e05.cpp, e08.cpp            # new
tools/evidence/entries/entry.cpp                   # one registration line each
tools/evidence/CMakeLists.txt                      # adds the sources
scripts/experiments/e05/analysis.py, e08/analysis.py   # step lists
tests/evidence/entries/m6/                         # shared M6 tests (with MG-946), fixtures, equiv cmake, shims
tests/r6/e05, e08 test files                       # load path only
docs/lab/engineering/rounds/round7/equivalence/e05.md, e08.md
```

**Structure Decision**: M6 tests live in tests/evidence/entries/m6/ (one program `test_m6_entries.cpp`, per-entry
fixture folders, one `equiv.cmake`, the Python test-only shims for the old side), registered from one include line,
disjoint from M1-M5 folders (research Y8).

## Complexity Tracking

No constitution violation.
