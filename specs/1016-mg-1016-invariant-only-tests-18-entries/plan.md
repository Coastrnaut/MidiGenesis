# Implementation Plan: Invariant-only tests for the 18 entries (MG-1016, F31-B)

**Branch**: `round8/mg-1015-1017-crosswalk` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1016-mg-1016-invariant-only-tests-18-entries/spec.md`

## Summary

Add a retained-invariant map (`tests/evidence/entries/minv/invariants.tsv`) with a CMake check and planted self-test,
and three small fixture-fed C++ invariant tests on the committed recorded dev cases: E17 step-loop failures (AC02),
E42 pair inputs (AC04) and E31 B = C (AC05), each with a `--mutate` mode registered as a `WILL_FAIL` mutant test.
E06 and E29 step loops and the product-behaviour invariants are mapped to existing tests by name; nothing in entry
code, old harnesses, registration files or the crosswalk changes.

## Technical Context

**Language/Version**: C++20 (MSVC/GCC/Clang) for the three invariant programs; CMake 3.25+ script mode for the map
check.

**Primary Dependencies**: `r7_entry_cases` (tests/r6/r7/entry_cases.h: builds recorded-case run folders and runs
`mg_evidence entry analyze` as a subprocess; product-free, links mg_test_harness only), the recorded dev archives
extracted at configure time (`<build>/r6-recorded/e17|e31|e42`), `mg_evidence` (subprocess).

**Storage**: tab-separated `invariants.tsv`; scratch run folders under the test's binary dir, removed at exit.

**Testing**: CTest `evidence.r8_invariant_map`, `evidence.r8_invariant_map_selftest`, `evidence.r8_inv_step_loops`,
`evidence.r8_inv_pair_fields`, `evidence.r8_inv_by_construction` and the three `..._mutant` (`WILL_FAIL`).

**Target Platform**: Windows x64 (record), Linux/macOS full builds (CI).

**Project Type**: test tooling.

**Performance Goals**: each invariant test under its 900 s timeout (the old E17/E31/E42 tests take well under that).

**Constraints**: dev and planted inputs only; no studio process, provider, registered run, `out/` or holdout; new
files only (FR-010); registration through `mg_r7_converted_test` so `governance.r7_test_oracle_allowlist` checks the
include and link allow-lists.

**Scale/Scope**: about 40 map rows for 20 entries; 3 programs of about 100-150 lines each.

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | C++ and CMake only. |
| II Offline deterministic core | PASS | No core change; tests offline and deterministic. |
| III Safe integrations | PASS | No provider, no network; recorded replies only. |
| IV Verified MIDI | N/A | |
| V Test-first evidence | PASS | Expected values hand-written; mutants registered as WILL_FAIL; map self-test planted. |
| VI Honest claims | PASS | Gaps are `harness`/`pending` rows listed as "not yet retirable"; AC05 estimand left to research. |
| VII Provenance/privacy | PASS | Committed dev fixtures only. |
| Qt-free mg_core | PASS | Programs link only the product-free harness. |
| Paid window / holdout | PASS | No holdout input; E43/E63 not touched. |

## Project Structure

### Documentation (this feature)

```text
specs/1016-mg-1016-invariant-only-tests-18-entries/
├── plan.md, research.md, data-model.md, quickstart.md, contracts/invariant-map.md, checklists/, tasks.md
```

### Source Code (repository root)

```text
tests/evidence/entries/
├── CMakeLists.txt                       # +1 include line (minv/CMakeLists.txt)
└── minv/                                # new, MG-1016
    ├── invariants.tsv                   # the retained-invariant map
    ├── invariant_map.cmake              # map check (cmake -P)
    ├── invariant_map_selftest.cmake     # planted maps
    ├── inv_step_loops.cpp               # AC02, E17 recorded cases
    ├── inv_pair_fields.cpp              # AC04, E42 recorded cases
    ├── inv_by_construction.cpp          # AC05, E31 recorded case
    └── CMakeLists.txt                   # registrations (mg_r7_converted_test + add_test)
```

**Structure Decision**: one new folder matching the plan's `tests/evidence/entries/m*`; disjoint from MG-1015's
`crosswalk/` (read-only input here) and from `tests/r6/**`.

## Complexity Tracking

No violations.
