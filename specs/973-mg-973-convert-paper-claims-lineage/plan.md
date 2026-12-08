# Implementation Plan: Convert the paper harnesses (claims, drift, lineage, tables) to C++/CTest

**Branch**: `feat/mg-970-973-evidence-harnesses` (group HB) | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

MG-973 converts eight paper harness files (thirteen CTests, 159 assertion sites, 55 of them T3 exact) to C++ programs
on `mg_core_tests` that run `mg_evidence claims|lineage|tables` as subprocesses, and re-points three evidence.py verdict
tests to cmake -P drivers over `mg_evidence results|cards check`.

1. **Claims root helper** `tests/r6/hb/hb_claims_root.{h,cpp}` (counterpart of claims_common.py): writes the planted
   experiments file, inventory, a byte copy of the repository's claim-table rules (LF), frozen.json with the rules
   sha256 computed in the test (sha256 of the LF-normalised file, independent rule), result and manifest files with
   entry hashes taken from `mg_evidence freeze write` (setup); the independent reference Holm (step-down, ties by index,
   as `ref_holm`); `RULE` and `INVENTORY` constants copied verbatim.
2. **Decimal text helper** `tests/r6/hb/decimal_text.h`: half-even rounding of a decimal string to n places and the
   `.6g` rendering used by the weights test, on digit strings only (clarification 3).
3. **Converted programs** ([contracts/converted-tests.md](contracts/converted-tests.md)):
   tests/r6/paper/claims/{claim_table_rules,family_holm_once,claim_table_weights,claim_table_no_instrument_backing}.cpp,
   tests/r6/paper/lineage/{lineage_chain,lineage_check,lineage_prov_schema}.cpp, tests/r6/paper/tables/tables.cpp
   (mode render|deterministic|all_outcomes), tests/r6/paper/drift/drift.cpp (mode clean|planted|unmarked; the study's
   numeral-spot, column-cell and plant/benign edit routines ported line by line with `hb::PyRandom`, seed 20261203 + k for edit class k and 20261203 + 8 + k for benign class k, as spec FR-005).
4. **Residual** tests/r6/paper/claims/residual_family_holm_once.py: the stats.holm call-count assertion copied
   verbatim (planted root passed in by path), failing loudly when evidence.py has no `family_table` (clarification 2);
   run by family_holm_once.cpp with `python -I`, OK line required.
5. **Re-pointed verdict tests** (clarification 1): tests/r6/paper/verdicts/{results_registry,validity_summary,
   validity_cards}.cmake; planted failing inputs written at run time into the work folder from the old self-test cases
   (missing row, changed outcome, file problem; stale summary count; edited result, edited card, stale summary,
   unregistered metric), then the repository check; registration in tests/governance/CMakeLists.txt keeps name,
   labels, timeout, guard and pass pattern and adds `FAIL_REGULAR_EXPRESSION "(^|[\r\n])FAIL "`.
6. **Registrations** in tests/r6/experiments.cmake switched in place through `mg_r7_converted_test`.
7. **Proof** in `evidence/`; the four T3 maps exact-only; fixture hashes of tests/r6/paper/** except citations.
8. **Removal**: old test files with replacements; claims_common.py and lineage_common.py with their last importer;
   tests/r6/paper/citations untouched.

## Technical Context

**Language/Version**: C++20; CMake >= 3.25
**Primary Dependencies**: mg_test_harness (MG-966), tests/r6/hb (MG-970/971: hb_evidence, PyRandom), `mg_evidence`
subprocess; Python for the residual file and the old side
**Storage**: scratch roots under the build tree; docs/lab/paper/manuscript.md and the rules file read only
**Testing**: the thirteen CTests plus three re-pointed; HA driver, map lint, property comparison
**Target Platform**: Windows x64 of record
**Project Type**: test conversion
**Performance Goals**: within TIMEOUT 300 s each (drift study: 480 drift-check runs as today)
**Constraints**: T1, T2, T3 exact, T4, OK-line rule, D/S/P, no network, no holdout, citations untouched
**Scale/Scope**: 9 programs (~2,000 lines), 2 helpers (~400 lines), 1 residual, 3 cmake drivers (~300 lines)

## Constitution Check

| Principle | Result |
|---|---|
| I Native Windows toolchain | pass |
| II Offline, deterministic; mg_core untouched | pass |
| III No provider or network | pass |
| V Evidence-backed | pass |
| VI Honest quality (verdict tests cannot pass silently) | pass |
| VII Provenance and privacy | pass |
| Tooling is C++ and CMake | pass |

Post-design re-check: unchanged, pass.

## Project Structure

```text
specs/973-mg-973-convert-paper-claims-lineage/ plan.md research.md data-model.md quickstart.md contracts/ evidence/ checklists/
tests/r6/hb/hb_claims_root.h/.cpp, decimal_text.h
tests/r6/paper/claims/*.cpp (4), residual_family_holm_once.py
tests/r6/paper/lineage/*.cpp (3), tests/r6/paper/tables/tables.cpp, tests/r6/paper/drift/drift.cpp
tests/r6/paper/verdicts/results_registry.cmake, validity_summary.cmake, validity_cards.cmake
tests/r6/experiments.cmake, tests/governance/CMakeLists.txt, tests/r6/end_user_paths/honesty-reasons.json
```

**Structure Decision**: as MG-970.

## Dependencies and ordering

- Work: MG-966; MG-970 hb_evidence; MG-971 PyRandom (drift).
- Gating: MG-910 (lineage), MG-911 (claims, tables, drift), MG-955 (release; brings MG-912 results/cards).
- MG-964/MG-965 hand-over: the residual Holm-count check fails once evidence.py loses `family_table`.
- Chore C31 baseline as MG-970.

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|---|---|---|
| Residual Python for one T3 assertion | It rests on an internal call (T3: keep in Python) | Dropping it breaks T2/T3; asserting an output proxy is not exact |
| Line-by-line port of the drift study | Planted edits must equal the old ones | Pinned edit lists go stale when the manuscript changes |
