# Record Safety Checklist: Two writers never break a song record

**Purpose**: Check that the requirements for simultaneous writers, failed writes and unchanged bytes are complete and clear
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: Reviewer-owned. `[x]` means that the reviewer found the requirement's quality sufficient, not that the work is done.

**"g34d" beside a tick**: independent reader, yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand from that report on 2026-12-30.

## Requirement Completeness

- [x] CHK001 (g34d) Are all places that add an entry covered by the rule? [Completeness, Spec §FR-010]
- [x] CHK002 (g34d) Are requirements given for both logs, the song record and the run decision log? [Completeness, Spec §FR-001]
- [x] CHK003 (g34d) Is it stated what happens to a log that did not exist before a failed first entry? [Completeness, Spec §FR-005]
- [x] CHK004 (g34d) Is the header of a new song covered? [Completeness, Spec §FR-009]

## Requirement Clarity

- [x] CHK005 (g34d) Is "a short time" given as a number? [Clarity, Spec §FR-002, §SC-003]
- [x] CHK006 (g34d) Is it clear which programs are kept apart (computer, user session)? [Clarity, Spec §FR-001, Assumptions]
- [x] CHK007 (g34d) Is "its own unfinished line" clear enough that text of another program is never removed? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK008 (g34d) Do FR-005 (cut the unfinished line) and FR-008 (never repair a broken log) agree? [Consistency]
- [x] CHK009 (g34d) Do the codes and outcomes in the contract match the requirements? [Consistency, Spec §FR-002, §FR-006]

## Acceptance Criteria Quality

- [x] CHK010 (g34d) Can "all entries are kept" be measured? [Measurability, Spec §SC-001]
- [x] CHK011 (g34d) Can "same bytes as before this feature" be measured? [Measurability, Spec §FR-007, §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK012 (g34d) Is a crashed or killed holder covered? [Coverage, Spec §FR-003]
- [x] CHK013 (g34d) Is an older program without the lock covered? [Edge Case, Spec §FR-004]
- [x] CHK014 (g34d) Is a failed clean-up covered? [Exception Flow, Spec §FR-006]
- [x] CHK015 (g34d) Is it stated what stays possible after a power cut? [Coverage, research R3]

## Wording and Privacy

- [x] CHK016 (g34d) Is it required that a refusal says that nothing was written? [Clarity, Spec §FR-002]
- [x] CHK017 (g34d) Are the new texts listed for the owner? [Traceability, research R5]
