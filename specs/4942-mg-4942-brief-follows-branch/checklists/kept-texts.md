# Kept Texts Checklist: The Brief panel follows the branch and the song in front (MG-4942)

**Purpose**: Review the quality of the requirements about which text is shown, stored or kept at every switch and opening
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This checklist is reviewer-owned. `[x]` means that the reviewer finds the requirement well written; it does not mean that the
work is done.

## Requirement Completeness

- [ ] CHK001 Is it stated what the panel shows for a branch or song without a brief? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 Are all the ways a song comes into the window named or covered by one rule? [Completeness, Spec §FR-002, §US2]
- [ ] CHK003 Is the result of the check of the other panels recorded with a reason for each? [Completeness, Spec §FR-009, Research §R7]

## Requirement Clarity

- [ ] CHK004 Is a typed text told apart from a text that the window put into the panel? [Clarity, Research §R2]
- [ ] CHK005 Is it clear which of two texts is shown and where the other one goes? [Clarity, Spec §FR-005, §Clarifications]
- [ ] CHK006 Is "named" defined by where the person reads it? [Clarity, Spec §FR-005, Contract]

## Requirement Consistency

- [ ] CHK007 Do the rules for a read-only song agree with those of MG-4767? [Consistency, Spec §Edge Cases]
- [ ] CHK008 Do the messages in the contract cover every case in which a text gives way? [Consistency, Contract, Data model]
- [ ] CHK009 Does "showing stores nothing" agree with a typed text becoming the song's at opening? [Consistency, Spec §FR-003, §FR-005]

## Acceptance Criteria Quality

- [ ] CHK010 Can "0 briefs replaced that weren't shown" be decided from the stored texts alone? [Measurability, Spec §SC-001]
- [ ] CHK011 Can "found again word for word" be decided for each scenario? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK012 Is it defined what happens when neither the song nor a file can take a text, at a switch and at an opening? [Coverage, Spec §FR-006, §Edge Cases]
- [ ] CHK013 Is the unreadable stored brief covered from its first showing to its replacement? [Coverage, Spec §FR-007]
- [ ] CHK014 Are a refused or cancelled switch and equal texts covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 Is it defined for a text with an access key what happens to a typed text, to a draft of an earlier version, and at the end of a Windows session? [Coverage, Spec §FR-011, §Edge Cases]

## Dependencies & Assumptions

- [ ] CHK015 Is the related fault that isn't repaired here named as out of scope? [Assumption, Spec §Assumptions]
