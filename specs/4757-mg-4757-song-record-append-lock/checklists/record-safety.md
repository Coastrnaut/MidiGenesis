# Record Safety Checklist: Two writers never break a song record

**Purpose**: Check that the requirements for simultaneous writers, failed writes and unchanged bytes are complete and clear
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: Reviewer-owned. `[x]` means that the reviewer found the requirement's quality sufficient, not that the work is done.

## Requirement Completeness

- [ ] CHK001 Are all places that add an entry covered by the rule? [Completeness, Spec §FR-010]
- [ ] CHK002 Are requirements given for both logs, the song record and the run decision log? [Completeness, Spec §FR-001]
- [ ] CHK003 Is it stated what happens to a log that did not exist before a failed first entry? [Completeness, Spec §FR-005]
- [ ] CHK004 Is the header of a new song covered? [Completeness, Spec §FR-009]

## Requirement Clarity

- [ ] CHK005 Is "a short time" given as a number? [Clarity, Spec §FR-002, §SC-003]
- [ ] CHK006 Is it clear which programs are kept apart (computer, user session)? [Clarity, Spec §FR-001, Assumptions]
- [ ] CHK007 Is "its own unfinished line" clear enough that text of another program is never removed? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK008 Do FR-005 (cut the unfinished line) and FR-008 (never repair a broken log) agree? [Consistency]
- [ ] CHK009 Do the codes and outcomes in the contract match the requirements? [Consistency, Spec §FR-002, §FR-006]

## Acceptance Criteria Quality

- [ ] CHK010 Can "all entries are kept" be measured? [Measurability, Spec §SC-001]
- [ ] CHK011 Can "same bytes as before this feature" be measured? [Measurability, Spec §FR-007, §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK012 Is a crashed or killed holder covered? [Coverage, Spec §FR-003]
- [ ] CHK013 Is an older program without the lock covered? [Edge Case, Spec §FR-004]
- [ ] CHK014 Is a failed clean-up covered? [Exception Flow, Spec §FR-006]
- [ ] CHK015 Is it stated what stays possible after a power cut? [Coverage, research R3]

## Wording and Privacy

- [ ] CHK016 Is it required that a refusal says that nothing was written? [Clarity, Spec §FR-002]
- [ ] CHK017 Are the new texts listed for the owner? [Traceability, research R5]
