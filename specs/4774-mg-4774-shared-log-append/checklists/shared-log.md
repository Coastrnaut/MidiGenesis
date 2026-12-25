# Shared Log Checklist: Two programs never lose a line in a shared log

**Purpose**: Check that the requirements for simultaneous writers, cut-off lines, lock limits and unchanged bytes are complete and clear
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: Reviewer-owned. `[x]` means that the reviewer found the requirement's quality sufficient, not that the work is done.

## Requirement Completeness

- [ ] CHK001 Is every log that more than one program can write named, with who changes it here and who doesn't? [Completeness, Spec §FR-007, §FR-008, Assumptions, research R4]
- [ ] CHK002 Are requirements given both for a writer with the shared step and for one without a lock? [Completeness, Spec §FR-001, §FR-003]
- [ ] CHK003 Is it stated what happens when the end of a log can't be read? [Completeness, Spec §FR-006]
- [ ] CHK004 Are the parts of H6 and H7 that are not done named? [Completeness, Assumptions, research R5]

## Requirement Clarity

- [ ] CHK005 Is the wait limit a number, and is it clear what the caller gets after it? [Clarity, Spec §FR-004]
- [ ] CHK006 Is "cut-off line" defined so that two readers would mark the same text? [Clarity, Key Entities]
- [ ] CHK007 Is it clear which programs and computers are kept apart? [Clarity, Edge Cases, Assumptions]
- [ ] CHK008 Is the order of lock, check, fresh line and append unambiguous? [Clarity, Spec §FR-003, contract]

## Requirement Consistency

- [ ] CHK009 Do FR-003 (fresh line) and FR-010 (never change a half line) agree? [Consistency]
- [ ] CHK010 Do FR-008 and FR-009 agree that the AI call log keeps its lock name, numbers, messages and bytes? [Consistency]
- [ ] CHK011 Is the difference to the song record of MG-4757 stated without a contradiction? [Consistency, Assumptions]

## Acceptance Criteria Quality

- [ ] CHK012 Can SC-001 and SC-003 be counted without knowing the code? [Measurability, Spec §SC-001, §SC-003]
- [ ] CHK013 Is the allowed extra time a number, and is it said what is measured? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK014 Are a full disk, a half write and a crashed lock holder covered? [Coverage, Spec §FR-002, §FR-004, Edge Cases]
- [ ] CHK015 Is an older version of the program that writes at the same time covered? [Edge Case]
- [ ] CHK016 Is it stated that a send doesn't start when its confirmation can't be written? [Coverage, Spec §FR-012]

## Privacy and Wording

- [ ] CHK017 Is it stated that no new content goes into any log? [Privacy, Spec §FR-009, plan Constitution Check]
- [ ] CHK018 Are the new texts that a person can see listed for the owner? [Traceability, research R6]
