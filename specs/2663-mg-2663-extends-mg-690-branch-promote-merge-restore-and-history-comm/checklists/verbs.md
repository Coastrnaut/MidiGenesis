# Branch Verbs Requirements Quality Checklist: MG-2663

**Purpose**: Unit tests for the requirements on the finding sentence, refusals, pinned hashes, parity and replay
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is the sentence wording defined for every semantic finding kind? [Completeness, Spec §Clarifications, contracts/semantic-text.md]
- [x] CHK002 Is "nothing changed" defined by named quantities (heads, version count, events, decisions)? [Completeness, Spec §FR-002, SC-003]
- [x] CHK003 Are the verbs whose heads are pinned listed (promote, merge, restore)? [Completeness, Spec §FR-003]
- [x] CHK004 Are the facts compared for parity listed? [Completeness, Spec §FR-004]
- [x] CHK005 Are the lines of the named script listed? [Completeness, Spec §US4]

## Requirement Clarity

- [x] CHK006 Is the beat format of the sentence fixed? [Clarity, Spec §Clarifications]
- [x] CHK007 Is the stock fixture named exactly and its read-only use stated? [Clarity, Spec §Assumptions, Clarifications]
- [x] CHK008 Is "identical" for a replayed line tied to the MG-697 replay report? [Clarity, Spec §FR-006, SC-004]

## Requirement Consistency

- [x] CHK009 Do FR-007 (fields unchanged, `text` added) and the contract agree? [Consistency, contracts/semantic-text.md]
- [x] CHK010 Is the exit code for refusals (7) the same across semantic and stale cases and MG-690/745? [Consistency, Spec §FR-002, FR-005]
- [x] CHK011 Are test names consistent between spec, plan and quickstart? [Consistency]

## Scenario and Edge Case Coverage

- [x] CHK012 Are accepted (not only refused) semantic merges covered? [Coverage, Spec §US1 scenario 2]
- [x] CHK013 Are parts without a name and clashes of more than two parts covered? [Edge Case, Spec §Edge Cases]
- [x] CHK014 Is a stale base covered for each of merge, promote and restore? [Coverage, Spec §US3]
- [x] CHK015 Is replay from a changed start addressed? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK016 Are the success criteria countable (100%, six hashes, 0 changes, lines identical = lines run)? [Measurability, Spec §SC-001..004]

## Dependencies and Assumptions

- [x] CHK017 Is a deliberate change of pinned hashes described? [Assumption, Spec §Assumptions]
- [x] CHK018 Are the offline and Qt-free constraints stated? [Dependency, Spec §FR-007, Assumptions]

## Notes

- Reviewed 2026-12-20 by the feature agent before analyze: 18/18 met; CHK008 needed FR-006 to name the MG-697 replay report (fixed).
