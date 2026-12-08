# Implementation Plan: Convert the in-process entry tests e34, e35, e36, e41, e46 and e65 to fixture-fed CTest tests

**Branch**: `feat/mg-980-982-entry-tests-2` (group HE) | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

Six Python entry tests that load `analysis.py` in process with a fake studio class and planted callables become six C++
test programs. Conventions are MG-980's and MG-981's (same branch); only the entry-specific parts differ. Each program
feeds recorded run folders (real-shaped D/S captures pinned by sha256, planted P folders for the old planted callables,
the route-stage catalog cases and the O10 refusals, `--test-overrides` files for the overridable attribute sets) to
`mg_evidence entry analyze --stage route|full` and, for E65, `entry step probe-brief|cells`, as a subprocess. It checks
the outputs against hand-written constants or pinned fixtures (T1), runs the entry's `residual_eNN.py` as a subprocess
for the module-attribute and source assertions, and runs the old bounded dry run through the runner as a subprocess (T4)
when the build has `midigenesis_ws`. Old and new run side by side in the MG-966 mutation driver; the old Python file is
deleted in the same commit that adds its replacement with the assertion map, mutation log and property comparison.

Per-entry design: [contracts/conversions.md](contracts/conversions.md). Residual dispositions per site:
[contracts/residual-dispositions.md](contracts/residual-dispositions.md). Registration:
[contracts/registration.md](contracts/registration.md).

## Technical Context

**Language/Version**: C++20 test programs (MG-966 `mg_test_program` on the `mg_core_tests` runner); CMake >= 3.25;
Python 3 stdlib (`python -I`) only for the six residual files (6.4 condition 3) and the retained runner (T4 subprocess)
**Primary Dependencies**: `mg_test_harness` (MG-966: `mgh::run`, `PlantedFolder`, `sha256File`, `parseJson`,
`canonical`, `firstDifference`, `Report`); the MG-975 recorded kit (`tests/harness/recorded/`) for planted run folders;
subjects as subprocesses only: `mg_evidence entry describe|analyze|step`, `scripts/experiments/run_experiment.py`
(dry-run part), `residual_eNN.py`
**Storage**: fixtures under `tests/r6/eNN/fixtures/` (committed, LF, sha256 in `MANIFEST.json`); real-shaped ones also in
`tests/r6/r7/recorded-fixtures.json`; work folders under the build tree only
**Testing**: the six converted CTests (same names), `governance.r7_residual_python`, `governance.r7_fixture_regeneration`,
`governance.r7_recorded_inputs_no_peek`, `governance.r7_test_oracle_allowlist`, `governance.r7_tests_no_holdout_names`;
evidence: maps, mutation log, property snapshots
**Target Platform**: Windows x64 (record); the fixture-fed part is portable, the dry-run part keeps its existing guards
**Project Type**: test tooling (no product change)
**Performance Goals**: fixture-fed part under 60 s per entry (reported); CTest timeouts unchanged (e34 300 s, e35 900 s,
e36 600 s, e41 600 s, e46 600 s, e65 300 s)
**Constraints**: T1 allow-lists (no product header or library; the subject is reached only as a subprocess); D/S/P/I
inputs only; `@HOLDOUT@` token instead of holdout paths; frozen.json, its pinned files (the six analysis files, the E34
injection corpus) and the deviation-log registration rows byte-identical; tests naming `midigenesis_ws` only inside
`if(TARGET midigenesis_ws)`; no provider or network call; E34 captures never in registered mode, identical/different only
**Scale/Scope**: 6 programs (~1,196 old Python lines; ~150-250 C++ lines each), 6 residual files (~20-60 lines; E46 and
E65 the largest), about 70 fixture run folders, 6 manifests, 165 mapped assertion sites

## Constitution Check

| Principle | Result |
|---|---|
| I Native Windows toolchain, CMake presets, no MinGW | pass (MSVC + presets; no new toolchain) |
| II Offline, deterministic; mg_core untouched and Qt-free | pass (no src/ change; fixture-fed part needs only mg_evidence, which is Qt-free) |
| III Modular engines and safe optional integrations | pass (no product change; no provider path touched) |
| IV Verified MIDI correctness | pass (no MIDI code change; E65 .mid/.mgl fixtures pinned by sha256) |
| V Test-first, evidence-backed | pass (old file is the oracle until old==new; mutation log per entry) |
| VI Honest quality and no fabricated evidence | pass (OK line only after every check; skip reasons unchanged; real-shaped fixtures from the real studio only) |
| VII Provenance, privacy, no-peek | pass (D/S/P/I classes in manifests; MG-975 scan; no registered mode; no holdout access; E34 no counts in summaries) |
| Tooling is C++ and CMake; Python only where the owner's rules allow | pass (residual files under 6.4 condition 3; runner and stats oracle retained per T4) |
| Experiment registration untouched (owner) | pass (FR-017; checked by `freeze --check` at the gate) |

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/982-mg-982-convert-entry-tests-e34-e35-e36-e41-e46-e65/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/ (conversions.md, residual-dispositions.md, registration.md)
├── checklists/ (requirements.md, conversion.md)
└── evidence/ (at implement: assertion maps, mutation cases and log, property snapshots, run-time figures)
```

### Source Code (repository root)

```text
tests/r6/eNN/                      # NN in 34, 35, 36, 41, 46, 65
├── test_eNN.cpp                   # converted test program (replaces test_eNN.py in the same commit)
├── residual_eNN.py                # from tests/r6/r7/residual_template.py (MG-975)
└── fixtures/
    ├── MANIFEST.json              # mg.r7.entry_fixtures/1
    ├── recorded/<case>/           # run folders: recorded/index.jsonl, call-NNNN.json, steps.json, manifest
    └── overrides/<case>.json      # --test-overrides files (test mode only)
tests/fixtures/r6/injection/manifest.json   # E34 corpus, pinned, read only
tests/r6/r7/recorded-fixtures.json          # appended: the real-shaped fixtures of these entries
tests/r6/experiments.cmake                  # the six add_test blocks switch COMMAND to the program;
                                            #   names and properties unchanged; one declared FAIL_REGULAR_EXPRESSION
```

**Structure Decision**: as MG-981: each program sits in its entry's existing folder; registration stays in
`tests/r6/experiments.cmake` inside the existing Python3_FOUND block, with the program built on `mg_core_tests` so the
core build runs the fixture-fed part.

## Phases

- **Phase 0 (research.md)**: decisions inherited from MG-980 (R1-R5, R9) plus the route-stage catalog cases, E34's
  capture source and diff, E35's C37 cells, E46's slope tolerance and overrides, E65's briefs and steps, and the source
  (import) checks.
- **Phase 1 (design)**: data-model.md, contracts (per-entry cases and groups, residual dispositions, registration),
  quickstart.
- **Implement order (when implementable)**: E41 and E36 first (fixture-only analysis, small residuals), then E34 (capture
  rules), E46 (slope tolerance), E65 (steps and briefs) and E35 last (waits on C37). Per entry: capture or plant fixtures,
  write the manifest, write the program and residual, run old and new under the mutation driver, write the map, compare
  properties, delete the old file in the same commit.

## Dependencies and ordering

See spec "When implementable". MG-982 is disjoint from MG-980 and MG-981 (different entry folders) and lands after them;
the shared files `tests/r6/experiments.cmake` and `tests/r6/r7/recorded-fixtures.json` are edited in separate blocks or
appended rows.

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|---|---|---|
| Residual run inside the same CTest | T2 keeps exactly one name per entry | a second CTest name changes the `ctest -N` list and the gate regex |
| Declared FAIL_REGULAR_EXPRESSION | the OK-line rule; a printed FAIL can never be hidden by a later OK line | dropping it relies only on the program's own discipline (fallback if research rules against property additions) |
| E65 dry run on a planted copy | BRIEFS is not overridable in MG-949 | editing the registered file breaks the registration rule |
| Source (import) checks kept residual | the checks read `analysis.py` text, which exists until MG-960..965 | dropping them loses old assertions (T2) |
