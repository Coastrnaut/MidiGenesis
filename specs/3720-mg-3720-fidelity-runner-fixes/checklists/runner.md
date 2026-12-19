# Runner Requirements Quality Checklist: Fidelity runner fixes (MG-3720)

**Purpose**: Unit tests for the requirements of the fidelity runner fixes (reviewer, before implement)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text adequate; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is the exact argument order of both product calls, including the dialect, specified? [Completeness, Spec §FR-001]
- [x] CHK002 Is the source of each row's dialect defined for set A, set B with a dialect and set B without one? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK003 Are the conditions that refuse a run before anything is written listed in full? [Completeness, Spec §FR-003, §FR-004]
- [x] CHK004 Is what the probe runs, on what input and where it is written defined? [Completeness, Clarifications]
- [x] CHK005 Is what happens to files already written when a stage cannot start mid-run defined? [Gap, Spec §FR-007, Edge Cases]
- [x] CHK006 Are the new run.json fields named with their types? [Completeness, Spec §Key Entities, data-model.md]

## Requirement Clarity

- [x] CHK007 Is "reason" mapped to a concrete place in rows.tsv? [Clarity, Clarifications]
- [x] CHK008 Are the valid values and default of `--stage-timeout` stated? [Clarity, Spec §FR-006]
- [x] CHK009 Is which probe outcomes are faults and which are tolerated stated? [Clarity, Clarifications]
- [x] CHK010 Is "unchanged" for arguments defined as byte for byte, naming the characters at risk? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK011 Do the runner fault exit code and diagnostic code agree across FR-003, FR-004, FR-007 and FR-009? [Consistency]
- [x] CHK012 Do the timeout and input-sha categories agree with the frozen definition's categories 1 and 2? [Consistency, Spec §Assumptions]
- [x] CHK013 Is the members.json rule the same for fidelity-run and fidelity-report? [Consistency, Spec §FR-009]

## Acceptance Criteria Quality

- [x] CHK014 Does each success criterion name a count or share that a planted test can measure? [Measurability, Spec §SC-001..006]
- [x] CHK015 Is the later re-run of record separated from this feature's committed tests? [Measurability, Spec §SC-007]

## Scenario and Edge Case Coverage

- [x] CHK016 Are paths with `%`, space, apostrophe and double quote covered, with the Windows limit stated? [Coverage, Edge Cases]
- [x] CHK017 Is a missing product binary covered as well as a usage refusal? [Coverage, US4]
- [x] CHK018 Is the case with no import command covered for the probe and the rows? [Coverage, Clarifications]
- [x] CHK019 Is parallel running (`--jobs`) addressed? [Coverage, Clarifications]

## Dependencies and Assumptions

- [x] CHK020 Is the dependency on mg_evidence_poll being found beside mg_evidence stated? [Assumption]
- [x] CHK021 Are the frozen definition, CHART scoring and the importer stated as unchanged? [Dependency, Spec §FR-010, Context]
- [x] CHK022 Is the no-dataset rule for tests stated? [Spec §FR-011]

## Notes

- Review fixes: CHK005 (mid-run fault leaves run.json, no rows.tsv) and CHK004 (probe folder removed) added to the spec.

- Reviewed by the feature agent under the autonomous rule; `/speckit-implement` reads these markers only.
