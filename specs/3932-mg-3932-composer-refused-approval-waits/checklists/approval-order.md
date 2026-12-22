# Approval Order Checklist: A composer change that the song refuses stays waiting

**Purpose**: quality of the requirements for refusal, retry and the next change
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written, not that it is implemented.

## Requirement Completeness

- [ ] CHK001 Is it stated which parts of a refused change stay the same (number, content, state, stored record)? [Completeness, Spec §FR-002]
- [ ] CHK002 Are the reasons for a refusal covered beyond locks (failed save, changed song, session cannot take it)? [Completeness, Spec §FR-002, §FR-004]
- [ ] CHK003 Is the state of the session's own copy of the song after a refusal specified? [Completeness, Spec §FR-003]
- [ ] CHK004 Is it specified what a waiting plan of the lead composer does to the session after a refusal? [Completeness, Spec §FR-008]

## Requirement Clarity

- [ ] CHK005 Is "after the song took it" clear for both forms of a song? [Clarity, Spec §FR-001]
- [ ] CHK006 Is it clear whether the list shows a refused change differently from one never approved? [Clarity, Spec §FR-002]
- [ ] CHK007 Is "holds nothing of the refused change" defined in a comparable way? [Clarity, Spec §SC-002]

## Requirement Consistency

- [ ] CHK008 Do "still approvable" and "not applied because the song changed" after an unlock agree with each other? [Consistency, Spec §SC-001, Story 2 scenario 2]
- [ ] CHK009 Does the feature agree with MG-1590 about what is said when the session record itself cannot be saved? [Consistency, Assumption]
- [ ] CHK010 Do the texts and codes in the contract agree with "as before" in the spec? [Consistency, Spec §FR-005, §FR-007]

## Scenario and Edge Case Coverage

- [ ] CHK011 Is the reopened session addressed, including a change that was never stored with it? [Coverage, Edge Case]
- [ ] CHK012 Is the last step (the session records what the song took) covered if it fails? [Coverage, Exception Flow]
- [ ] CHK013 Is a second approval of the same row after a failed save bounded to one stored version? [Coverage, Recovery, Spec §FR-006]
- [ ] CHK014 Are both song forms named for each story, or the reason given why not? [Coverage, Spec §Story 3]

## Non-Functional and Acceptance Quality

- [ ] CHK015 Are the rules on consent, resend and silent provider switch stated for the refusal? [Privacy, Spec §FR-008, Assumptions]
- [ ] CHK016 Is the number of notices per attempt specified? [Clarity, Edge Cases]
- [ ] CHK017 Is the planted fault defined together with the stories that must notice it? [Measurability, Spec §SC-003]

## Notes

- `/speckit-implement` reads these marks and does not change them.
