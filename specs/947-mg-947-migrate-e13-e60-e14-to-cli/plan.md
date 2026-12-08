# Implementation Plan: Migrate E13, E60 and E14 to the CLI with equivalence proofs

**Branch**: `feat/mg-947-948-migration-wave7` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/947-mg-947-migrate-e13-e60-e14-to-cli/spec.md`

## Summary

E13 (196 lines), E60 (162) and E14 (279) become Python step lists over the old studio calls; each writes steps.json
(shared design D2) and calls `mg_evidence entry analyze --entry Exx`. E13 reads the loader's census and records through
two declared `studio corpus census|read` calls (the loader moved to the studio, MG-913) instead of the in-process
corpus.py, after corpus.missing_local_sources lists the absent sources (steps.json `absent`). E60 keeps its per-case loop; `entry step
--step cases` checks the frozen case set with the core generator of `studio lab lock-cases` (MG-922) and `entry step
--step plan` answers each case's edit ops from the recorded `info` reply and the kept snapshot. E14 keeps its cell
loop; `entry step --step grid` answers the adapter, the mock scripts and the cell arguments. The C++ analyses (e13.cpp,
e60.cpp, e14.cpp in tools/evidence/entries) rebuild every result and run file byte for byte. Equivalence on S/P (old
tests' simulators and synthetic corpus) plus real-binary dry runs on planted roots; reports equivalence/e13.md, e60.md,
e14.md.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja agent preset); Python 3.12 step lists
**Primary Dependencies**: M1 entry common code (entry.*, recorded.*, pyjson.*), M4 helpers (m4common.*: recorded call
reader, Python text formatting), mg_core lock_cases (`e60Cases`, MG-922) and py_random, MG-909 recording step, MG-907
`mg_evidence equiv`, studio `corpus census|read` (MG-913) and `audit export`
**Storage**: run-folder files (steps.json, recorded/, inputs/ kept files)
**Testing**: CTest `research.r7_equiv_e13|e60|e14` (one Python harness per entry, tests/r6/<entry>/test_<entry>_entry.py)
and `research.r7_equiv_e13|e60|e14_failing_verdict`; `research.r6_e13`, `research.r6_e13_loader_parity`,
`research.r6_e60`, `research.r6_e14` (old tests, load path only)
**Target Platform**: Windows x64 runs of record; portable C++ (no `_WIN32` outside seams)
**Project Type**: CLI tooling plus experiment scripts
**Performance Goals**: each equivalence CTest within 1,200 s
**Constraints**: byte-identical results and run files; Qt-free; offline, no provider or paid call; no registered
inputs; never the holdout or its backup; the recorded MG-286/375/642 sources are not read as current (deviation item
23); no attribution lines or home paths in committed files
**Scale/Scope**: three step lists of about 60-110 lines; e13.cpp ~350, e60.cpp ~300, e14.cpp ~350 lines

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | pass: MSVC/CMake presets, no MinGW |
| II Offline, deterministic core | pass: no network, no provider; E60 draws CPython's MT19937 through py_random |
| III Modular, safe integrations | pass: mg_evidence links mg_core only; mg_core stays Qt-free |
| IV Verified MIDI correctness | pass: no SMF logic moves |
| V Test-first, evidence-backed | pass: pinned, refusal, override, key-presence, failing-verdict and equivalence tests |
| VI Honest quality | pass: S estimates never reported; E14 labelled mock |
| VII Provenance/licence | pass: no copied music; MIT kept |

Post-design re-check: pass (no new dependency).

## Project Structure

### Documentation (this feature)

```text
specs/947-mg-947-migrate-e13-e60-e14-to-cli/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/entries-e13-e60-e14.md
└── checklists/requirements.md, review.md
```

### Source Code (repository root)

```text
tools/evidence/entries/e13.cpp, e60.cpp, e14.cpp     # new
tools/evidence/entries/entry.h, entry.cpp             # one declaration and one registration line each (M7 block)
tools/evidence/CMakeLists.txt                         # adds the sources (M7 block)
scripts/experiments/e13/analysis.py, e60/analysis.py, e14/analysis.py   # step lists
tests/r6/e13/test_e13_entry.py, e60/test_e60_entry.py, e14/test_e14_entry.py   # equivalence harnesses
tests/evidence/entries/m7/CMakeLists.txt              # oracle export and CTest registration (with MG-948)
tests/r6/e13, e60, e14 old test files                 # load path only
tests/r6/end_user_paths/honesty-reasons.json          # the harnesses join the reviewed python-checks entry
docs/lab/engineering/rounds/round7/equivalence/e13.md, e60.md, e14.md
```

**Structure Decision**: M7 registration lives in tests/evidence/entries/m7/ (one include line), disjoint from the M1-M6
blocks; harnesses follow the M1/M2 per-entry layout.

## Complexity Tracking

No constitution violation.
