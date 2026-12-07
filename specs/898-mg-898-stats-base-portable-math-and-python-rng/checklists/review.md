# Requirements Review Checklist: Experiment statistics base (MG-898)

**Purpose**: Unit tests for the requirements writing of MG-898 (determinism, oracle parity, draw order, B1 constants,
real-shaped captures, Qt-free core, CLI catalog and exit codes, no-peek)
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are all elementary functions stats.py calls (not only exp, erfc, lgamma) covered by a Python-equality requirement? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the oracle version (CPython 3.12) and platform (Windows x64, dynamic runtime) of "Python's values" stated? [Completeness, Spec §Assumptions]
- [ ] CHK003 - Are the random.Random operations needed by later features (random, getrandbits, _randbelow, randrange, gauss, sample) all listed? [Completeness, Spec §FR-004]
- [ ] CHK004 - Is every registered constant that `studio stats describe` reports enumerated in a contract? [Completeness, contracts/stats-describe.md]
- [ ] CHK005 - Are catalog obligations (params schema, result schema, side effect, examples, exit codes, regenerated docs and client) stated for the new command? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK006 - Is "bit for bit" defined as equality of the 64-bit patterns (not printed decimals)? [Clarity, Spec §US1]
- [ ] CHK007 - Are the Python `sum()` rules (integer start, compensation, final correction) distinguished from the plain sum used by `stats.mean`? [Clarity, Spec §FR-002, research D2]
- [ ] CHK008 - Is the repr notation switch point and exponent format specified unambiguously? [Clarity, research D3]
- [ ] CHK009 - Is "draw order" defined by seeding, number of draws per resample and index mapping, with the fixtures and seed named? [Clarity, Spec §US2, research D5]

## Requirement Consistency

- [ ] CHK010 - Do the CTest names in the spec, plan and quickstart agree with round7-plan.md MG-898 acceptance? [Consistency, Spec §SC-005]
- [ ] CHK011 - Is the option naming (`--data`, not `--input`) consistent with the studio's existing global `--input` meaning? [Consistency, research D6]
- [ ] CHK012 - Is the non-Windows behaviour of the bit-equality test consistent with reproduction-rules.md (library differences reported, never a pass)? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK013 - Are the success criteria countable (6,000 values, 12 sequences, 3 draw-order records, 0 differences)? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK014 - Is a planted failure required for the no-std-distributions governance check? [Acceptance Criteria, Spec §US4, §FR-006]
- [ ] CHK015 - Is pin staleness detectable (pins re-derived from stats.py by the governance test)? [Acceptance Criteria, Spec §FR-009]

## Scenario and Edge Case Coverage

- [ ] CHK016 - Are lgamma poles, small arguments and the reflection branch covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 - Are non-finite numbers in JSON output specified? [Edge Case, Spec §Clarifications]
- [ ] CHK018 - Are seed edge cases (0, above 2^32, negative) for random.Random specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK019 - Is the usage-error path of `studio stats describe` (extra words, unknown params) given an exit code? [Exception Flow, Spec §US3]

## Non-Functional Requirements

- [ ] CHK020 - Is the Qt-free, network-free placement in mg_core required? [Constitution, Spec §FR-008]
- [ ] CHK021 - Are determinism build constraints (-ffp-contract=off, no fast-math, no -march=native) stated? [Non-Functional, Spec §FR-008]
- [ ] CHK022 - Is the no-peek rule (pins only from dev, synthetic or MG-721 fixtures; never registered inputs or out/r6-holdout) stated? [Non-Functional, Spec §FR-009]

## Dependencies, Assumptions and Governance

- [ ] CHK023 - Is the coordination constraint with chore C18 (portable_math.cpp and mg_core per-file options untouched) recorded? [Dependency, plan.md Technical Context]
- [ ] CHK024 - Is stats.py's role as the unchanged parity oracle and binding holder until MG-905 stated? [Dependency, Spec §FR-010]
- [ ] CHK025 - Is the B1 override rule (constants changed on the command line are written to `overrides`) stated? [Governance, Spec §FR-011]
- [ ] CHK026 - Is the real-shaped-inputs rule (checklist condition 9: every result key appears in a real captured output, key-presence test) stated? [Governance, Spec §FR-012]
- [ ] CHK027 - Is the measured C runtime limitation (exp not correctly rounded) documented as an assumption with its evidence? [Assumption, research D1]

## Notes

- `/speckit-implement` reads checklist state; markers change only through the reviewer's evaluation.
