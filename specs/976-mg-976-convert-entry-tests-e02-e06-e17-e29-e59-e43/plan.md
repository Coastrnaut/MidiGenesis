# Implementation Plan: Convert the in-process entry tests e02, e06, e17, e29, e59 and e43 to fixture-fed CTest tests

**Branch**: `feat/mg-976-979-entry-tests-1` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/976-mg-976-convert-entry-tests-e02-e06-e17-e29-e59-e43/spec.md`

## Summary

Replace six Python tests that load `analysis.py` in process with C++ test programs (one per entry, linked only to the HA
helper library `mg_test_harness`) that build planted run folders from sha256-pinned fixtures with the MG-975 kit, run
`mg_evidence entry analyze` (and `entry step` per step for E06 and E17) as a subprocess, and check results, records and
exit codes against hand-written constants. Internal-access assertions move to `tests/r6/eNN/residual_eNN.py` (MG-975
template) run as `python -I` subprocess. The real-binary dry runs become `research.r6_eNN_dry_run` CTests under
`if(TARGET midigenesis_ws)`. Each old file is deleted only with its equivalence proof (assertion map, mutation log,
property comparison) in the same change.

## Technical Context

**Language/Version**: C++20 (MSVC, existing presets); CMake 3.x; Python 3.12 only for residual files (`python -I`)
**Primary Dependencies**: `mg_test_harness` (MG-966: run, PlantedFolder, sha256, canonical JSON, Report), MG-975 kit
(planted run-folder helper, fixture registry, residual template), `mg_evidence entry describe|step|analyze` (MG-930..935)
**Storage**: committed fixtures under `tests/r6/eNN/fixtures/` with `manifest.json`; run folders under the test work dir
**Testing**: CTest (`research.r6_eNN`, `research.r6_eNN_dry_run`, `governance.r7_residual_python`,
`governance.r7_fixture_regeneration`, `governance.r7_test_oracle_allowlist`), MG-966 mutation driver
**Target Platform**: Windows x64 (runs of record); Linux presets build the same tests (no platform branches needed)
**Project Type**: test conversion (no product change)
**Performance Goals**: each converted test within its old TIMEOUT (E02 900, E06 900, E17 600, E29 600/900, E59 300, E43 900 s)
**Constraints**: no studio process in the fixture-fed part; inputs D/S/P/I only; no holdout path text committed;
frozen registration byte-identical; mg_core Qt-free; no src/include/tools change
**Scale/Scope**: 6 test files, 1,859 Python lines; 244 old assertion sites on main; 88 planted cases; 32 residual
baseline sites (e06 14, e59 6, e17 5, e29 4, e43 3) plus the extra sites of the spec annex

## Constitution Check

| Principle | Result |
|---|---|
| I Native Windows toolchain, CMake presets, no MinGW | pass |
| II Offline, deterministic; mg_core untouched and Qt-free; no network or provider call | pass |
| IV Verified MIDI correctness (SMF fixtures checked against pinned bytes, never round-tripped through smf.cpp) | pass |
| V Test-first, evidence-backed (old test stays oracle until the mutation run proves old == new) | pass |
| VI Honest quality (OK line only on full pass, FAIL lines plus FAIL_REGULAR_EXPRESSION, planted failing cases) | pass |
| VII Provenance and privacy (fixtures from D/S/P/I only, manifest-listed, no holdout or sealed briefs) | pass |
| Tooling is C++ and CMake (Python only in the T3/6.4 residual files) | pass |
| Owner rule "dont touch the experiment regrestration" (frozen.json, pinned files, deviation-log rows unchanged) | pass |

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/976-mg-976-convert-entry-tests-e02-e06-e17-e29-e59-e43/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/converted-tests.md     # per-entry CTest, program, allow-list, fixtures, planted cases
├── contracts/fixtures.md            # fixture manifest, registry rows, @HOLDOUT@ token
├── checklists/requirements.md, checklists/conversion.md
├── evidence/                        # written at implement: assertion-map-eNN.md, mutation log, props diff, equivalence notes
└── tasks.md
```

### Source Code (repository root)

```text
tests/r6/eNN/                        # NN in 02 06 17 29 59 43
├── test_eNN.cpp                     # converted test program (replaces test_eNN.py)
├── residual_eNN.py                  # internal-access assertions only (not for E02 if all alias sites are unneeded)
└── fixtures/manifest.json + fixture files (real-shaped D/S/I and planted P)
tests/r6/experiments.cmake           # registrations via mg_r7_converted_test(); dry-run tests under if(TARGET midigenesis_ws)
tests/r6/r7/recorded-fixtures.json   # appended rows (MG-975 registry)
tests/honesty-reasons.json           # keys for the new dry-run names
```

**Structure Decision**: one C++ program per entry in the entry's existing test folder, registered by the HA helper with
RUNNER `mg_core_tests` (no Qt), keeping the old CTest name; fixtures live beside the test.

## Complexity Tracking

| Exception | Why needed | Simpler alternative rejected because |
|---|---|---|
| Residual Python files | 6.4 condition 3: assertions on internal calls or non-overridable constants | dropping them would lose T3 assertions |
| Separate dry-run CTests | core gate build lacks midigenesis_ws | keeping the dry run inside research.r6_eNN would need Qt in the core build |

## Update 2026-12-08 (implement on the merged helpers; spec divergence note and Session 2026-12-08)

- `tests/harness/entry_run.h` (header only, product-free, standard library and tests/harness only): `RunFolder` builds a
  planted run folder (recorded calls with sha256 index lines in the runner's MG-909 form, run files, steps.json) and the
  MG-975 mutations (drop a listing line, change a recorded file after listing, remove a file or the listing, other run
  id); `analyze`, `step` and `describe` run `mg_evidence entry ...` as a subprocess and parse its JSON with the HA reader;
  `at(doc, "a.b[0].c")` path access and number/text helpers.
- Each converted program links `mg_test_harness` only (ALLOW_LINKS empty, ALLOW_INCLUDES empty: entry_run.h is a
  tests/harness header) and is registered from a per-entry fragment `tests/r6/eNN/eNN.cmake` included by
  tests/r6/experiments.cmake, which keeps the old add_test name, labels, timeout and pass pattern.
- Residual Python only for a site that `entry describe` checks or a shaped planted input cannot express; the
  assertion map row says which.
- Dry runs (`research.r6_eNN_dry_run`) run the repository runner on a planted root as a subprocess (T4), registered only
  `if(TARGET midigenesis_ws)`.
