# Implementation Plan: Convert the in-process entry tests e01, e07, e44, e51, e42 and e47 to fixture-fed CTest tests

**Branch**: `feat/mg-976-979-entry-tests-1` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/978-mg-978-convert-entry-tests-e01-e07-e44-e51-e42-e47/spec.md`

## Summary

Same design as MG-976: one C++ test program per entry, linked only to `mg_test_harness`, building planted run folders
from sha256-pinned fixtures with the MG-975 kit and running `mg_evidence entry analyze` (plus `entry step --step
pair-fields` for E42) as subprocesses; checks against hand-written constants and `entry describe`; two residual files
(residual_e44.py, residual_e47.py, T4); six `research.r6_eNN_dry_run` CTests under `if(TARGET midigenesis_ws)`; the lead
rulings (E42 P/I, E51 kappa, E44 C29) as exact planted cases; each old file deleted only with its proof in the same change.

## Technical Context

**Language/Version**: C++20 (MSVC presets); CMake; Python 3.12 only for residual_e44.py and residual_e47.py (`python -I`)
**Primary Dependencies**: `mg_test_harness` (MG-966), MG-975 kit, `mg_evidence entry describe|step|analyze` (MG-939..941),
`mg_evidence equiv` diff tool (E42 class I, MG-941)
**Storage**: `tests/r6/eNN/fixtures/` with `manifest.json`; run folders in the test work dir; E42 class I output in
`out/r7-equiv/e42/` (uncommitted)
**Testing**: CTest `research.r6_eNN`, `research.r6_eNN_dry_run`, `governance.r7_residual_python`,
`governance.r7_fixture_regeneration`, `governance.r7_test_oracle_allowlist`, `governance.r7_tests_no_holdout_names`,
`governance.temp_leak` (E51); MG-966 mutation driver
**Target Platform**: Windows x64 (runs of record); Linux presets build the same tests
**Project Type**: test conversion (no product change)
**Performance Goals**: within the old timeouts (E01 600, E07 600, E44 600, E51 600, E42 900, E47 600 s)
**Constraints**: no studio process in the fixture-fed part; D/S/P/I inputs only; no holdout path text committed; FR-014
files byte-identical; mg_core Qt-free; no src/include/tools change; no class I value committed
**Scale/Scope**: 6 files, 1,450 Python lines; 182 old assertion sites on main plus 5 raw-table sites; 48 planted cases plus
7 ruling plants; 22 residual baseline sites (E51 9, E44 7, E42 3, E01 1, E07 1, E47 1) plus the extra sites of
the spec annex

## Constitution Check

| Principle | Result |
|---|---|
| I Native Windows toolchain, CMake presets, no MinGW | pass |
| II Offline, deterministic; mg_core untouched and Qt-free; no network or provider call (E42 mock only in the dry run) | pass |
| IV Verified MIDI correctness (E01/E07 smf diff fixtures checked against pinned bytes) | pass |
| V Test-first, evidence-backed (old test stays oracle until the mutation run proves old == new) | pass |
| VI Honest quality (OK line only on full pass, FAIL lines plus FAIL_REGULAR_EXPRESSION, planted failing cases) | pass |
| VII Provenance and privacy (fixtures from D/S/P/I only; class I output uncommitted; no sealed briefs) | pass |
| Tooling is C++ and CMake (Python only in the two T4 residual files) | pass |
| Owner rule "dont touch the experiment regrestration" (FR-014 files unchanged) | pass |

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/978-mg-978-convert-entry-tests-e01-e07-e44-e51-e42-e47/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/converted-tests.md, contracts/fixtures.md
├── checklists/requirements.md, checklists/conversion.md
├── evidence/          # at implement: assertion maps, mutation log, props diff, equivalence notes
└── tasks.md
```

### Source Code (repository root)

```text
tests/r6/eNN/          # NN in 01 07 44 51 42 47
├── test_eNN.cpp, test_eNN_dry_run.cpp
├── residual_e44.py, residual_e47.py   # E44 and E47 only
└── fixtures/manifest.json + fixtures
tests/r6/experiments.cmake, tests/r6/r7/recorded-fixtures.json, tests/honesty-reasons.json
```

**Structure Decision**: as MG-976 (RUNNER `mg_core_tests`, old CTest names kept, fixtures beside the test).

## Complexity Tracking

| Exception | Why needed | Simpler alternative rejected because |
|---|---|---|
| residual_e44.py, residual_e47.py | the result-schema and result-p checks call retained Python (T4) | a C++ copy here would duplicate a module another feature ports |
| Six dry-run CTests | core gate build lacks midigenesis_ws | keeping them inside the fixture-fed test needs Qt there |
