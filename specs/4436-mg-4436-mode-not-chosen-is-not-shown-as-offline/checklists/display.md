# Display Checklist: A network mode that was not chosen is not shown as Offline (MG-4436)

**Purpose**: is it specified so that the studio never names a mode that nobody chose, and so that nothing else changes?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [ ] CHK001 Is every place named that says the network mode before a choice, with its old and its new text? [Completeness, Spec §The gap today, §FR-004]
- [ ] CHK002 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-008, §Assumptions]
- [ ] CHK003 Is it said that nothing changes in what is sent, refused or stopped? [Completeness, Spec §FR-005]
- [ ] CHK004 Is it said what a screen reader reads? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK005 Is it clear that "Not chosen yet" is no entry, and why? [Clarity, Spec §FR-002, §Clarifications]
- [ ] CHK006 Is it clear which uses of the word "Offline" are not the network mode and stay? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [ ] CHK007 Do the new texts, the note and the line in the send window say the same about Claude Code? [Consistency, Spec §The gap today, §US1]
- [ ] CHK008 Does the rule for a mode that can no longer be read go together with MG-4379? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [ ] CHK009 Can every criterion be counted without judgement? [Measurability, Spec §SC-001..003]
- [ ] CHK010 Does each requirement have a scenario, a criterion or a named document? [Measurability, Spec §FR-001..009]

## Edge Case Coverage

- [ ] CHK011 Are the list closed without a pick, the second program and the restart covered? [Coverage, Spec §Edge Cases, §US2]
