# Delivery Stores Checklist: No song is lost from the catalogue when deliveries overlap or stop

**Purpose**: Check that the requirements for overlapping deliveries, a stopped delivery, errors and unchanged formats are complete and clear
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: Reviewer-owned. `[x]` means that the reviewer found the requirement's quality sufficient, not that the work is done.

## Requirement Completeness

- [ ] CHK001 Are all things that deliveries of a run share named? [Completeness, Overview, Spec §FR-001]
- [ ] CHK002 Is it stated what a repeated delivery puts back, for each of print, row and note? [Completeness, Spec §FR-005]
- [ ] CHK003 Are the refusals before the album is touched kept as a requirement? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK004 Is the wait limit a number, and is it clear what the person does after it? [Clarity, Spec §FR-007, User Story 1]
- [ ] CHK005 Is "missing" clear for a row, a print and a note? [Clarity, Spec §FR-005, data-model]
- [ ] CHK006 Is it clear when the note is not written? [Clarity, Spec §FR-005, Edge Cases]

## Requirement Consistency

- [ ] CHK007 Does "unchanged" with something put back contradict no other requirement? [Consistency, Spec §FR-006, §FR-008, Clarifications]
- [ ] CHK008 Is the change against MG-3658 named? [Consistency, Assumptions]

## Acceptance Criteria Quality

- [ ] CHK009 Can each success criterion be measured with a count or a comparison of bytes? [Measurability, Spec §SC-001 to §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK010 Is each place where a delivery can stop covered, also those this feature leaves as they are? [Recovery, Edge Cases, research R4]
- [ ] CHK011 Is a different print under the same number covered for a first and a repeated delivery? [Edge Case, Clarifications, contract]
- [ ] CHK012 Is a first delivery without an index or a print store covered? [Edge Case]
- [ ] CHK013 Is an older version of the program that delivers at the same time covered? [Edge Case]
- [ ] CHK014 Are a store that can't be read and a store in use covered? [Exception, Spec §FR-007]

## Formats and Wording

- [ ] CHK015 Is it stated that older rows, prints and album files keep their bytes? [Completeness, Spec §FR-003, §FR-008, §FR-010]
- [ ] CHK016 Are the new texts that a person can see listed for the owner? [Traceability, research R5]

## Notes

- Items stay open for the outside judge. `/speckit-implement` reads this state and doesn't change it.
