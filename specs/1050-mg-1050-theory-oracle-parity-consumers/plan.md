# Implementation Plan: Independent theory oracle, part b: parity and consumers (MG-1050, F34-b)

**Branch**: `round8/mg-1047-1050-oracles` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1050-mg-1050-theory-oracle-parity-consumers/spec.md`

## Summary

Prove `mg_oracle_theory` (MG-1049) equals the frozen Python reference on the whole development grid (1,976 runs per
program), then move consumers: the product theory check test gets `--oracle <exe>` and its registration passes the
native oracle (no Python needed), and a new boundary test runs the oracle as a separate process on 6 synthetic replay
passages shaped like E51 (full `check`, definitions 1) and E52 (key estimate, `kk`, definitions 1) with failure
propagation. The retained-invariant map rows for E51/E52 change from `pending` to `native-new` naming the new tests.
No product, Python, fixture or entry-script change; the entry call-site switch waits for the run window.

## Technical Context

**Language/Version**: CMake 3.25 script mode (drivers); C++20 (one test program change)
**Primary Dependencies**: `mg_oracle_theory` (MG-1049); Python 3.10+ only for the parity test's reference side
**Storage**: `tests/oracles/theory/parity/` (driver, grid note), `tests/oracles/theory/boundary/` (6 notes files,
expected findings, 2 planted stub oracles as CMake scripts), `tests/evidence/entries/minv/invariants.tsv` (2 rows)
**Testing**: new `oracle.theory_parity` (TIMEOUT 1800, PROCESSORS 2), `oracle.theory_entry_boundary` (TIMEOUT 300);
changed `core.r6_theory_voice_checkers`; regression `evidence.*invariant_map*`, `governance.oracle_independence`,
`^(governance|docs)\.`
**Target Platform**: Windows x64 of record; Linux/macOS run the same CMake drivers
**Project Type**: tests and test registration
**Performance Goals**: parity within 1,800 s on a loaded machine (about 2,000 Python process starts dominate)
**Constraints**: reads committed files only (fixtures, manifests, protocol); never `out/`, experiment outputs or the
holdout; Python reference and entry scripts unchanged (crosswalk start "PRE (entry call sites: WIN)")
**Scale/Scope**: about 300 lines of CMake, about 30 lines of C++ in the check program, 6 passages + expectations

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains | Pass: drivers in CMake; the product test stops needing Python. |
| II Offline, deterministic | Pass: committed inputs only; byte comparison. |
| IV Verified correctness | Pass: whole-grid parity plus non-vacuity by the four mutation switches. |
| V Test-first with evidence | Pass: boundary expectations and planted stubs written before the switch; logs saved. |
| VI Honest quality | Pass: fallback runs counted and reported, never hidden; no silent oracle skip. |
| Run-window rule | Pass: no `scripts/experiments/**` change; call-site switch deferred and recorded. |

Post-design re-check: unchanged, Pass.

## Project Structure

### Documentation (this feature)

```text
specs/1050-mg-1050-theory-oracle-parity-consumers/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/oracle-flag-and-boundary.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/oracles/theory/parity/TheoryParity.cmake    # manifest + frozen-list checks, grid loop, fallback compare, mutations
tests/oracles/theory/boundary/
├── EntryBoundary.cmake                           # separate-process calls, compare, failure propagation
├── passages/e51_*.notes.json, e52_*.notes.json   # 3 + 3 synthetic replay passages (hand-built)
├── expected/*.json                               # hand-written findings / key estimate
└── stub_exit5.cmake, stub_badjson.cmake          # planted failing oracles (run via cmake -P)
tests/oracles/theory/Register.cmake               # + the two tests (file owned by MG-1049)
tests/r6/theory/voice/voice_checkers_check.cpp    # --oracle <exe> (test program, not a fixture)
tests/core/CMakeLists.txt                         # theory block: pass --oracle when TARGET mg_oracle_theory
tests/evidence/entries/minv/invariants.tsv        # E51/E52 pending rows -> native-new (S8)
```

**Structure Decision**: parity and boundary live beside the oracle; the only edits outside `tests/oracles` are the
check program's option, its registration and the two map rows. tests/governance/CMakeLists.txt is not touched (S11
no-op), so no wait on MG-1048 for that file.

## Complexity Tracking

None.
