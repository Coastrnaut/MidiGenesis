# Implementation Plan: Convert the in-process entry tests e48, e49, e39, e50, e56 and e58 to fixture-fed CTest tests

**Branch**: `feat/mg-976-979-entry-tests-1` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/979-mg-979-convert-entry-tests-e48-e49-e39-e50-e56-e58/spec.md`

## Summary

Same design as MG-976: one C++ test program per entry, linked only to `mg_test_harness`, building planted run folders
from sha256-pinned fixtures with the MG-975 kit and running `mg_evidence entry analyze` (with `--stage`, `--root`,
`--code` where defined) plus `entry step --entry E48 --step stage1` as subprocesses; checks against hand-written
constants and `entry describe`; one residual file (residual_e48.py, T4); five `research.r6_eNN_dry_run` CTests under
`if(TARGET midigenesis_ws)` (E39's runner block stays in its program); the lead rulings (E48 load_stored pin, E49 n=300
and off-list capture seeds, E50 raise and override recording, E39 C29 item 3 and C35) as exact planted cases.

## Technical Context

**Language/Version**: C++20 (MSVC presets); CMake; Python 3.12 only for residual_e48.py (`python -I`) and the runner
subprocess (T4)
**Primary Dependencies**: `mg_test_harness` (MG-966), MG-975 kit, `mg_evidence entry describe|step|analyze` (MG-940,
MG-942..944)
**Storage**: `tests/r6/eNN/fixtures/` with `manifest.json`; run folders in the test work dir
**Testing**: CTest `research.r6_eNN`, `research.r6_eNN_dry_run`, `governance.r7_residual_python`,
`governance.r7_fixture_regeneration`, `governance.r7_test_oracle_allowlist`, `governance.r7_tests_no_holdout_names`;
MG-966 mutation driver
**Target Platform**: Windows x64 (runs of record); Linux presets build the same tests
**Project Type**: test conversion (no product change)
**Performance Goals**: within the old timeouts (E48 600, E49 600, E39 1800, E50 1800, E56 900, E58 600 s)
**Constraints**: no studio process in the fixture-fed part; D/S/P/I inputs only; no capture seed on a registered list; no
holdout path text committed; FR-014 files byte-identical; mg_core Qt-free; no src/include/tools change
**Scale/Scope**: 6 files, 1,313 Python lines; 163 old assertion sites on main; 52 planted cases plus 10 ruling plants; 8
residual baseline sites (E48 3, E49 2, E39 1, E50 1, E58 1, E56 0) plus the extra sites of the spec annex

## Constitution Check

| Principle | Result |
|---|---|
| I Native Windows toolchain, CMake presets, no MinGW | pass |
| II Offline, deterministic; mg_core untouched and Qt-free; no network or provider call | pass |
| IV Verified MIDI correctness (E58 SMF hashes and E56 snapshot fixtures checked against pinned bytes) | pass |
| V Test-first, evidence-backed (old test stays oracle until the mutation run proves old == new) | pass |
| VI Honest quality (OK line only on full pass, FAIL lines plus FAIL_REGULAR_EXPRESSION, planted failing cases) | pass |
| VII Provenance and privacy (fixtures from D/S/P/I only; no registered seeds; no sealed briefs) | pass |
| Tooling is C++ and CMake (Python only in residual_e48.py and the T4 runner calls) | pass |
| Owner rule "dont touch the experiment regrestration" (FR-014 files unchanged) | pass |

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/979-mg-979-convert-entry-tests-e48-e49-e39-e50-e56-e58/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/converted-tests.md, contracts/fixtures.md
├── checklists/requirements.md, checklists/conversion.md
├── evidence/          # at implement: assertion maps, mutation log, props diff, equivalence notes
└── tasks.md
```

### Source Code (repository root)

```text
tests/r6/eNN/          # NN in 48 49 39 50 56 58
├── test_eNN.cpp, test_eNN_dry_run.cpp (not E39)
├── residual_e48.py    # E48 only
└── fixtures/manifest.json + fixtures
tests/r6/experiments.cmake, tests/r6/r7/recorded-fixtures.json, tests/honesty-reasons.json
```

**Structure Decision**: as MG-976 (RUNNER `mg_core_tests`, old CTest names kept, fixtures beside the test).

## Complexity Tracking

| Exception | Why needed | Simpler alternative rejected because |
|---|---|---|
| residual_e48.py | load_stored and the file-assembly helpers stay Python (ruling, MG-940 W5) | porting them would change the loader's reason text |
| Five dry-run CTests | core gate build lacks midigenesis_ws | keeping them inside the fixture-fed test needs Qt there |
