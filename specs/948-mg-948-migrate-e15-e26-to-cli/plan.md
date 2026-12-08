# Implementation Plan: Migrate E15 and E26 to the CLI with equivalence proofs

**Branch**: `feat/mg-947-948-migration-wave7` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/948-mg-948-migrate-e15-e26-to-cli/spec.md`

## Summary

E15 (296 lines) and E26 (259) become Python step lists. E15 keeps the catalog call and the polled unit calls; `entry
step --step plan` answers the units (ids, canaries, the canary song and brief texts, the mock schedule text, the
arguments) from the recorded catalog, the root's fixtures and the run seed; the step list writes the files, makes the
calls with `poll=True` and copies each unit's poll record into steps.json; `entry analyze --entry E15` computes the rows,
the census, the import-table diagnostic (PE import scan in C++) and the outcome. E26 keeps the arm orchestration in the
step list through evidence.py functions (run-all, clean-room worktree and build, bundling, control copies); `entry
analyze --entry E26` compares the named bundles with the C++ clean-room comparison (MG-910 `compareReport`,
`openBundle`), writes census.json and judges. Equivalence on S/P (old test simulators, planted bundles) plus a bounded
real-binary dry run for E15 and the dry run for E26; reports equivalence/e15.md and e26.md.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja agent preset); Python 3.12 step lists
**Primary Dependencies**: M1 entry common code, M4/M7 helpers (m4common, m7common), MG-910 bundle code (bundle.h),
MG-909 recording step, MG-907 `mg_evidence equiv`, the runner's endpoint poller (unchanged)
**Storage**: run-folder files (steps.json, recorded/, canary/, census.json)
**Testing**: CTest `research.r7_equiv_e15|e26` and `_failing_verdict`; old tests `research.r6_e15`,
`research.r6_e15_entry_1..4`, `research.r6_e26` (load path only)
**Target Platform**: Windows x64 runs of record; portable C++ (the PE scan reads bytes, no Windows API)
**Project Type**: CLI tooling plus experiment scripts
**Performance Goals**: each equivalence CTest within 1,800 s (E15 real dry run: one song, one brief)
**Constraints**: byte-identical results and run files (E15 real runs: poll timing declared volatile); Qt-free;
offline; no registered inputs; never the holdout; no attribution lines or home paths in committed files
**Scale/Scope**: two step lists of about 60-110 lines; e15.cpp ~450, e26.cpp ~350 lines

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | pass |
| II Offline, deterministic core | pass: no network; canaries from sha256 of seed and unit |
| III Modular, safe integrations | pass: mg_evidence links mg_core only |
| IV Verified MIDI correctness | pass: no SMF logic moves |
| V Test-first, evidence-backed | pass: pinned, refusal, key, failing-verdict and equivalence tests |
| VI Honest quality | pass: mock and offline labels kept; no S estimate reported |
| VII Provenance/licence | pass |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/948-mg-948-migrate-e15-e26-to-cli/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/entries-e15-e26.md
└── checklists/requirements.md, review.md
```

### Source Code (repository root)

```text
tools/evidence/entries/e15.cpp, e26.cpp               # replace the M7 stubs
scripts/experiments/e15/analysis.py, e26/analysis.py  # step lists
tests/r6/e15/test_e15_entry.py, e26/test_e26_entry.py # equivalence harnesses
tests/evidence/entries/m7/CMakeLists.txt              # registration (shared with MG-947)
tests/r6/e15/test_e15.py, e26/test_e26.py             # load path only
docs/lab/engineering/rounds/round7/equivalence/e15.md, e26.md
```

**Structure Decision**: same M7 blocks as MG-947 (entry.h/entry.cpp/CMake lines already added for E15/E26).

## Complexity Tracking

No constitution violation.
