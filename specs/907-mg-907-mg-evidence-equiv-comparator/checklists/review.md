# Requirements Review Checklist: mg_evidence equiv (MG-907)

**Purpose**: Unit tests for the requirements of MG-907 (completeness, consistency between FR and Clarifications/plan, testability, registered-input refusals, determinism, condition 9, evidence logs named)
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item satisfied; it says nothing about implementation.

## Requirement Completeness

- [x] CHK001 - Are all four commands named with every argument the plan and contract use (including compare `--out`, run `--exclude` and `--root`)? [Completeness, Spec §FR-001, FR-006, FR-009, FR-010]
- [x] CHK002 - Are the compared files of a run folder enumerated (result.json, raw.json, manifest hashes, songs index and songs)? [Completeness, Spec §FR-001]
- [x] CHK003 - Is every excluded run-specific field listed by name, including the default code-identity exclusions of `equiv run`? [Completeness, Spec §FR-003, FR-006]
- [x] CHK004 - Are all refusals (holdout, backup, sealed, R6-004, registered seeds, class I run, class I statistic, registered mode, non-empty WORK) stated with their exit code? [Completeness, Spec §FR-006..FR-008]
- [x] CHK005 - Are the four schema files named with their location? [Completeness, Spec §FR-012]
- [x] CHK006 - Is cleanup of the checkouts after a failing step required? [Completeness, Spec §FR-006, data-model.md State]

## Requirement Clarity

- [x] CHK007 - Is each tolerance class defined by a decidable rule (key names, value range) with its numeric bound? [Clarity, Spec §FR-002, research.md D1-D2]
- [x] CHK008 - Is "first difference" defined by an order and a path syntax? [Clarity, Spec §Clarifications, FR-004]
- [x] CHK009 - Is the overall verdict rule (worst wins, order given) unambiguous? [Clarity, Spec §FR-004]
- [x] CHK010 - Is the causes file format and its allowed causes defined, and float_order reserved to the tool? [Clarity, Spec §FR-005]
- [x] CHK011 - Is "the old tree" defined (export at REV over the current commit's other files)? [Clarity, Spec §FR-006, Assumptions]

## Requirement Consistency

- [x] CHK012 - Do the input classes accepted by `equiv run` (FR-006) agree with the class I refusal (FR-007)? [Consistency]
- [x] CHK013 - Do the Clarifications (python -I, report output, causes schema) appear in the FRs they change? [Consistency, Spec §FR-005, FR-006, FR-010]
- [x] CHK014 - Do the exit codes in the contract agree with the spec's FR-004, FR-007..FR-009? [Consistency, contracts/evidence-equiv.md]
- [x] CHK015 - Is the statistic tolerance in FR-002 the same as research D2? [Consistency]

## Acceptance Criteria Quality

- [x] CHK016 - Is every success criterion countable (6 of 6, 2 of 2, 8 of 8, repeat identity, 2 of 2 tests)? [Measurability, Spec §SC-001..SC-005]
- [x] CHK017 - Does SC-003's count of 8 match the refusal list of FR-006..FR-008? [Measurability, Spec §SC-003]
- [x] CHK018 - Do the acceptance scenarios state Given/When/Then for each of the four stories? [Coverage, Spec §User Stories]

## Scenario and Edge Case Coverage

- [x] CHK019 - Are missing files, unparsable JSON, type changes, NaN strings and one-sided runner failures covered? [Edge Case, Spec §Edge Cases]
- [x] CHK020 - Is the library_unspecified "never a pass" rule covered by a scenario or FR? [Coverage, Spec §FR-005, Edge Cases]
- [x] CHK021 - Is export of symlinks or submodules and of an unknown revision specified? [Edge Case, Spec §FR-009]

## Non-Functional: privacy, no-peek, determinism

- [x] CHK022 - Is it stated that refused locations are never listed or opened, and that refusals happen before any process starts or file is written? [Security, Spec §FR-008, SC-003]
- [x] CHK023 - Is registered mode (`--bin-root`) unreachable, including through runner pass-through arguments? [Security, Spec §FR-006, FR-008]
- [x] CHK024 - Are repeat identity and the absence of clock, host and absolute paths outside `environment` required? [Determinism, Spec §FR-011]
- [x] CHK025 - Are estimate values kept out of the report text (withheld fields named)? [No-peek, Spec §FR-010]

## Dependencies, Assumptions, Evidence

- [x] CHK026 - Is condition 9 (real-shaped inputs, key presence that fails on a missing key) required with the fixture source named? [Traceability, Spec §FR-013, research.md D7]
- [x] CHK027 - Are the predecessor (MG-906) and the B2 consumer of the export named? [Dependency, Spec §Input]
- [x] CHK028 - Are the evidence logs named (CTest names, pass lines, WORK/comparison.json and WORK/run.json)? [Traceability, Spec §FR-006, FR-014, quickstart.md]
