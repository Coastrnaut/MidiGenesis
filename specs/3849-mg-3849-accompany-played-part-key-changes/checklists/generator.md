# Generator Requirements Quality Checklist: Accompaniment follows key changes

**Purpose**: Validate the quality of the MG-3849 requirements (byte-identity, key-change correctness, report, planted fault) before implementation
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met, not that the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the rule for which key holds in each played bar fully stated (first key, key changes, ties at one bar, changes outside the played bars)? [Completeness, Spec §FR-001, Edge Cases]
- [ ] CHK002 - Are the report's new contents (stretch bounds and key, order) specified? [Completeness, Spec §FR-004]
- [ ] CHK003 - Is what the result song keeps of the played song's key map specified? [Completeness, Spec §FR-006a]
- [ ] CHK004 - Are refusal codes required to stay unchanged, and are they named? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 - Is "byte-identical" defined against a concrete reference (the previous single-key result, field by field)? [Clarity, Spec §FR-003, SC-002]
- [ ] CHK006 - Is "in the right key" made measurable (chord tones belong to the stretch's scale)? [Clarity, Spec §SC-001]
- [ ] CHK007 - Is "a planted single-key reading" defined precisely enough to build (one key for the whole part over a two-key song)? [Clarity, Spec §FR-007, US1 scenario 3]

## Requirement Consistency

- [ ] CHK008 - Is the key-stretch rule stated as the same one the harmonize command uses, with no conflicting second rule? [Consistency, Spec §FR-001, Clarifications]
- [ ] CHK009 - Do the report-count requirements agree with byte-identity for one stretch? [Consistency, Spec §FR-005, FR-003]

## Acceptance Criteria Quality

- [ ] CHK010 - Does every success criterion carry a count or share that can be checked objectively? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK011 - Are Given/When/Then scenarios written for both user stories? [Acceptance Criteria, Spec §US1, US2]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are a late-starting part, a change back to the same key and a change at or before the first played bar covered? [Coverage, Spec §Edge Cases]
- [ ] CHK013 - Is the mid-bar key change explicitly placed out of scope? [Edge Case, Spec §Clarifications]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK014 - Are determinism and the Qt-free core constraint stated? [Non-Functional, Plan §Technical Context]
- [ ] CHK015 - Is the assumption that no golden or stored song depends on a key-change accompaniment recorded? [Assumption, Spec §Assumptions]
- [ ] CHK016 - Is the gated MG-1535 contract left unedited, with this folder as the record of the change? [Dependency, Spec §Assumptions, contracts/accompany-keys.md]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
