# Requirements Review Checklist: `studio lab control` and `studio lab perturb` (MG-919)

**Purpose**: Unit tests for the requirements (CLI contract, byte identity with E59/E64/E02, seeded determinism,
equivalence inputs, condition 9, error mapping) before tasks and implementation
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean code is done.
Reviewer: the slot agent, against spec.md, plan.md, data-model.md and contracts/lab-inputs-cli.md.

## Requirement Completeness

- [x] CHK001 Are all three control kinds and their E59 names specified? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 Are the shape rules (first tempo, first metre, whole bars, defaults, empty song) specified? [Completeness, Spec §FR-002, Story 1]
- [x] CHK003 Are the frozen strengths of every perturbation level listed? [Completeness, Spec §FR-004]
- [x] CHK004 Is the swap pair rule and the bar length defined? [Completeness, Spec §FR-005, Research D4]
- [x] CHK005 Are all result keys of both commands listed, with values for not_applicable and swap? [Completeness, Contract, §FR-007]

## Requirement Clarity

- [x] CHK006 Is the seed semantics of perturb (final seed, one generator per run) stated? [Clarity, Clarifications]
- [x] CHK007 Is the random generator for each command named unambiguously (core stream vs Python random)? [Clarity, §FR-003, §FR-004]
- [x] CHK008 Is "notes moved" defined for each kind (changed notes; swap: note-ons moved)? [Clarity, Contract]
- [x] CHK009 Is "pitched non-drum note" defined (channel other than 10, i.e. index 9)? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK010 Do status names agree between spec, contract and data model? [Consistency]
- [x] CHK011 Does the exit-code set agree between FR-008, Story 3 and the contract? [Consistency]
- [x] CHK012 Are the test names consistent between the input, SC-003 and the plan? [Consistency]

## Acceptance Criteria Quality

- [x] CHK013 Is SC-001 measurable (songs x kinds x seeds, zero differing files)? [Measurability]
- [x] CHK014 Is SC-002 measurable (songs x kinds x levels x at least three seeds; swap on every plan with a pair)? [Measurability]

## Scenario and Edge Case Coverage

- [x] CHK015 Are error flows specified with exit codes (missing file, unknown kind, bad strength, missing seed, existing output, malformed SMF)? [Coverage, Story 3]
- [x] CHK016 Is the refused-metre case covered? [Edge Case]
- [x] CHK017 Are jitter clamping at 0 and a zero-share displace covered? [Edge Case]
- [x] CHK018 Is the drum-only song (not_applicable) covered for displace and transpose-top, and is jitter's behaviour on it stated? [Edge Case, Story 2]
- [x] CHK019 Is `--plan` misuse covered (with a non-swap kind, missing for swap)? [Edge Case, Contract]
- [x] CHK020 Is `--dry-run` defined? [Coverage, Story 3]

## Non-Functional, Inputs and Evidence

- [x] CHK021 Are D/S/P inputs named and registered inputs excluded? [Spec §FR-009, Clarifications]
- [x] CHK022 Is condition 9 stated with the key list and a failing key-presence test? [Spec §FR-010, Contract]
- [x] CHK023 Is determinism across runs and platforms required? [Spec §FR-003, §SC-005]
- [x] CHK024 Is the evidence log (equivalence.md) named? [Plan]
- [x] CHK025 Is "scripts/experiments unchanged" stated? [Spec §FR-011]

## Dependencies and Assumptions

- [x] CHK026 Are the MG-917 and MG-918 dependencies and the MG-898 replacement documented? [Assumptions, Plan]

## Review notes

- CHK009 fixed: FR-006 defines drums as MIDI channel 10 (index 9).
- CHK018 fixed: Edge Cases state jitter applies to a drum-only song while displace and transpose-top are not_applicable.
- Result: 26/26 met after the fixes.
