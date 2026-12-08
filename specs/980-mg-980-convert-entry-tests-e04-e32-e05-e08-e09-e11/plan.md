# Implementation Plan: Convert the in-process entry tests e04, e32, e05, e08, e09 and e11 to fixture-fed CTest tests

**Branch**: `feat/mg-980-982-entry-tests-2` (group HE) | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

Six Python entry tests that load `analysis.py` in process with a fake studio become six C++ test programs. Each feeds
recorded run folders (real-shaped D/S captures pinned by sha256, planted P folders for the old planted callables and the
O10 refusals, `--test-overrides` files for the old overridable attribute sets) to `mg_evidence entry analyze` / `entry
step` as a subprocess, checks the outputs against hand-written constants or pinned fixtures (T1), runs the entry's
`residual_eNN.py` as a subprocess for the module-attribute and internal-call assertions, and runs the old dry-run part
through the runner as a subprocess (T4) when the build has `midigenesis_ws`. Old and new run side by side in the MG-966
mutation driver; the old Python file is deleted in the same commit that adds its replacement with the assertion map,
mutation log and property comparison.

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
`governance.r7_recorded_inputs_no_peek`, `governance.r7_test_oracle_allowlist`, `governance.r7_tests_no_holdout_names`
(all MG-966/MG-975 checks that read the new files); evidence: maps, mutation log, property snapshots
**Target Platform**: Windows x64 (record); the fixture-fed part is portable (no Windows-only call), the dry-run part keeps
its existing guards
**Project Type**: test tooling (no product change)
**Performance Goals**: fixture-fed part under 60 s per entry (reported); CTest timeouts unchanged (600 s, E11 300 s)
**Constraints**: T1 allow-lists (no product header or library; the subject is reached only as a subprocess); D/S/P/I
inputs only; `@HOLDOUT@` token instead of holdout paths; frozen.json, its pinned files and the deviation-log registration
rows byte-identical; tests naming `midigenesis_ws` only inside `if(TARGET midigenesis_ws)`; no provider or network call
**Scale/Scope**: 6 programs (~1,350 old Python lines; ~150-250 C++ lines each), 6 residual files (~30-80 lines), about
60 fixture run folders, 6 manifests, 142 mapped assertion sites

## Constitution Check

| Principle | Result |
|---|---|
| I Native Windows toolchain, CMake presets, no MinGW | pass (MSVC + presets; no new toolchain) |
| II Offline, deterministic; mg_core untouched and Qt-free | pass (no src/ change; fixture-fed part needs only mg_evidence, which is Qt-free) |
| III Modular engines and safe optional integrations | pass (no product change; no provider path touched) |
| IV Verified MIDI correctness | pass (no MIDI code change; real-shaped fixtures pinned by sha256) |
| V Test-first, evidence-backed | pass (old file is the oracle until old==new; mutation log per entry) |
| VI Honest quality and no fabricated evidence | pass (OK line only after every check; skip reasons unchanged; real-shaped fixtures from the real studio only) |
| VII Provenance, privacy, no-peek | pass (D/S/P/I classes in manifests; MG-975 scan; no registered mode; no holdout access) |
| Tooling is C++ and CMake; Python only where the owner's rules allow | pass (residual files under 6.4 condition 3; runner and stats oracle retained per T4) |
| Experiment registration untouched (owner) | pass (FR-017; checked by `freeze --check` at the gate) |

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/980-mg-980-convert-entry-tests-e04-e32-e05-e08-e09-e11/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/ (conversions.md, residual-dispositions.md, registration.md)
├── checklists/ (requirements.md, conversion.md)
└── evidence/ (at implement: assertion maps, mutation cases and log, property snapshots, run-time figures)
```

### Source Code (repository root)

```text
tests/r6/eNN/                      # NN in 04, 32, 05, 08, 09, 11
├── test_eNN.cpp                   # converted test program (replaces test_eNN.py in the same commit)
├── residual_eNN.py                # from tests/r6/r7/residual_template.py (MG-975)
└── fixtures/
    ├── MANIFEST.json              # mg.r7.entry_fixtures/1
    ├── recorded/<case>/           # run folders: recorded/index.jsonl, call-NNNN.json, steps.json, manifest
    └── overrides/<case>.json      # --test-overrides files (test mode only)
tests/r6/e11/fixtures/lab-rank-dev-*.json   # existing real captures, byte-unchanged (shared with chore C28's test)
tests/r6/r7/recorded-fixtures.json          # appended: the real-shaped fixtures of these entries
tests/r6/experiments.cmake                  # the six add_test/set_tests_properties blocks switch COMMAND to the program;
                                            #   names and properties unchanged; one declared FAIL_REGULAR_EXPRESSION
tests/r6/end_user_paths/honesty-reasons.json  # unchanged keys for runner programs (test-runners); no new script key
```

**Structure Decision**: each converted program sits in its entry's existing folder so the governance and gate regexes,
the fixture folder names and `git log` history stay with the entry; registration stays in `tests/r6/experiments.cmake`
(inside the existing Python3_FOUND block, because the residual step needs Python), with the program built on
`mg_core_tests` so the core build runs the fixture-fed part.

## Phases

- **Phase 0 (research.md)**: decisions on one CTest name per entry, the FAIL expression, fixture layout and manifest,
  override fixtures, the E08 capture, the E11 shared attribute file, the E32 scope without dry run, internal calls without a
  surviving surface.
- **Phase 1 (design)**: data-model.md (fixture manifest, override file, case log), contracts (per-entry cases and groups,
  residual dispositions, registration), quickstart (how to run and verify).
- **Implement order (when implementable)**: E05 and E09 first (smallest, no loop), then E11 (after C28/C29), E04 (after
  C36; T3), E32 (after C35), E08 last (loop entry, bounded real capture). Per entry: capture or plant fixtures, write the
  manifest, write the program and residual, run old and new under the mutation driver, write the map, compare properties,
  delete the old file in the same commit.

## Dependencies and ordering

See spec "When implementable". Within the group, MG-980 is disjoint from MG-981 and MG-982 (different entry folders);
the shared files `tests/r6/experiments.cmake` and `tests/r6/r7/recorded-fixtures.json` are edited in separate blocks or
appended rows, merged by the group branch.

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|---|---|---|
| Residual run inside the same CTest | T2 keeps exactly one name per entry | a second CTest name changes the `ctest -N` list and the gate regex |
| Declared FAIL_REGULAR_EXPRESSION | the brief's OK-line rule; a printed FAIL can never be hidden by a later OK line | dropping it relies only on the program's own discipline (kept as the fallback if research rules against property additions) |
| E08 capture on D songs with timing-only volatile pointers | kill timing varies; R6-004 songs are registered | pinning raw timing would make regeneration flaky; using R6-004 songs adds no-peek risk |
