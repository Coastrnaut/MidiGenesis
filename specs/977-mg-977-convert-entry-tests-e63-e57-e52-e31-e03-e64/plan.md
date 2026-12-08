# Implementation Plan: Convert the in-process entry tests e63, e57, e52, e31, e03 and e64 to fixture-fed CTest tests

**Branch**: `feat/mg-976-979-entry-tests-1` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/977-mg-977-convert-entry-tests-e63-e57-e52-e31-e03-e64/spec.md`

## Summary

Same design as MG-976: one C++ test program per entry, linked only to `mg_test_harness`, building planted run folders
from sha256-pinned fixtures with the MG-975 kit and running `mg_evidence entry analyze` plus the entry's `entry step`
commands (E57 random-plans, E52 passages, E31 briefs, E64 perturbations and writer) as subprocesses; checks against
hand-written constants; one residual file (E52, BAR_P0 describe check); six `research.r6_eNN_dry_run` CTests under
`if(TARGET midigenesis_ws)`; each old file deleted only with its proof in the same change.

## Technical Context

**Language/Version**: C++20 (MSVC presets); CMake; Python 3.12 only for residual_e52.py (`python -I`)
**Primary Dependencies**: `mg_test_harness` (MG-966), MG-975 kit, `mg_evidence entry describe|step|analyze` (MG-936..938)
**Storage**: `tests/r6/eNN/fixtures/` with `manifest.json`; run folders in the test work dir
**Testing**: CTest `research.r6_eNN`, `research.r6_eNN_dry_run`, `governance.r7_residual_python`,
`governance.r7_fixture_regeneration`, `governance.r7_test_oracle_allowlist`, `governance.r7_tests_no_holdout_names`;
MG-966 mutation driver
**Target Platform**: Windows x64 (runs of record); Linux presets build the same tests
**Project Type**: test conversion (no product change)
**Performance Goals**: within the old timeouts (E63 900, E57 900, E52 600, E31 900, E03 1200 with PROCESSORS 2, E64 300 s)
**Constraints**: no studio process in the fixture-fed part; D/S/P/I inputs only; synthetic holdout stand-in only for E63;
no holdout path text committed; FR-014 files byte-identical; mg_core Qt-free; no src/include/tools change
**Scale/Scope**: 6 files, 1,543 Python lines; 204 old assertion sites on main; 42 planted cases; 34 residual baseline
sites (E52 17, E03 11, E57 2, E64 2, E63 1, E31 1) plus the extra sites of the spec annex

## Constitution Check

| Principle | Result |
|---|---|
| I Native Windows toolchain, CMake presets, no MinGW | pass |
| II Offline, deterministic; mg_core untouched and Qt-free; no network or provider call | pass |
| IV Verified MIDI correctness (E03/E64 SMF fixtures checked against pinned bytes, never round-tripped through smf.cpp) | pass |
| V Test-first, evidence-backed (old test stays oracle until the mutation run proves old == new) | pass |
| VI Honest quality (OK line only on full pass, FAIL lines plus FAIL_REGULAR_EXPRESSION, planted failing cases) | pass |
| VII Provenance and privacy (fixtures from D/S/P/I only; E63 stand-in only; no sealed briefs) | pass |
| Tooling is C++ and CMake (Python only in residual_e52.py) | pass |
| Owner rule "dont touch the experiment regrestration" (FR-014 files unchanged) | pass |

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/977-mg-977-convert-entry-tests-e63-e57-e52-e31-e03-e64/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/converted-tests.md, contracts/fixtures.md
├── checklists/requirements.md, checklists/conversion.md
├── evidence/          # at implement: assertion maps, mutation log, props diff, equivalence notes
└── tasks.md
```

### Source Code (repository root)

```text
tests/r6/eNN/          # NN in 63 57 52 31 03 64
├── test_eNN.cpp, test_eNN_dry_run.cpp
├── residual_e52.py    # E52 only
└── fixtures/manifest.json + fixtures
tests/r6/experiments.cmake, tests/r6/r7/recorded-fixtures.json, tests/honesty-reasons.json
```

**Structure Decision**: as MG-976 (RUNNER `mg_core_tests`, old CTest names kept, fixtures beside the test).

## Complexity Tracking

| Exception | Why needed | Simpler alternative rejected because |
|---|---|---|
| residual_e52.py | BAR_P0 is not overridable; describe check keeps the T3-adjacent constant visible | dropping it would lose the old BAR_P0 assertion |
| Six dry-run CTests | core gate build lacks midigenesis_ws | keeping them inside the fixture-fed test needs Qt there |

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
