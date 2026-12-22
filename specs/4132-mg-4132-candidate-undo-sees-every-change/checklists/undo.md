# Undo Checklist: Undo of a kept candidate never drops a later change without a word

**Purpose**: Requirement quality for the whole-song rule, the reasons, old records and the person's ways
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.
`/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [ ] CHK001 - Are all parts of the song that count as a change listed, with what is left out? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK002 - Is the fixed list of change words and their order given? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the behaviour without a later change stated as "as today"? [Completeness, Spec §FR-003]
- [ ] CHK004 - Is the check before Apply covered by the same rule, and its reason words given? [Completeness, Spec §FR-004]
- [ ] CHK005 - Are old records' ids and hashes required to stay unchanged, with what "unchanged" means? [Completeness, Spec §FR-005, §SC-004]

## Requirement Clarity

- [ ] CHK006 - Is it defined which locks count (track, note, section, chord, region)? [Clarity, Spec Edge Cases]
- [ ] CHK007 - Is the wording for several kinds at once given with an example? [Clarity, Clarifications]
- [ ] CHK008 - Is "nothing is lost" made concrete (the song stays at the version before Undo)? [Clarity, Spec US1]

## Requirement Consistency

- [ ] CHK009 - Is the change-kind list the same in the spec, the data model and MG-4133? [Consistency, Spec §FR-002]
- [ ] CHK010 - Do the spec's command-line words agree with the plan (no new command, the shared rule on `studio chart patch`)? [Consistency, Spec §FR-006, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK011 - Does each ledger AC (AC-1..5) map to a story, FR or SC that can be measured? [Traceability, Spec US1-US3, §FR-006]
- [ ] CHK012 - Is the planted fault for AC-1 named? [Measurability, Spec §SC-003]
- [ ] CHK013 - Is "one test each" for the five kinds expressed as a count? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [ ] CHK014 - Is a later note change covered? [Coverage, Spec Edge Cases]
- [ ] CHK015 - Is the case of a change made and then reverted before Undo covered? [Edge Case, Spec Edge Cases]
- [ ] CHK016 - Is the case of a candidate that was never applied covered? [Exception Flow, Gap]

## Dependencies and Assumptions

- [ ] CHK017 - Is the boundary with the Apply step owned by MG-4146 stated? [Dependency, Spec Assumptions]
- [ ] CHK018 - Is the assumption that full base and result songs are already kept stated? [Assumption, Spec Assumptions]

## Notes

- Reviewer: the lead's rule is that each item is judged against spec, plan and contracts before analyze.
