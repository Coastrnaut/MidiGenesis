# Song Text As Data Checklist: The AI is told that song text is not an instruction (MG-4410)

**Purpose**: is it specified clearly what changes now, what waits for the owner, and what stays in the chart?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write the
specification judges them.

## Requirement Completeness

- [ ] CHK001 Are all actions named that send chart text of a song, and both connections? [Completeness, Spec §FR-008]
- [ ] CHK002 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-011, §Assumptions]
- [ ] CHK003 Is it said for each action whether comments are sent, before and after part 2? [Completeness, contracts/comments.md]

## Requirement Clarity

- [ ] CHK004 Is the line between part 1 and part 2 so clear that nobody builds part 2 without the owner's yes? [Clarity, Spec §Requirements]
- [ ] CHK005 Is "comment" defined so that `F#` is none? [Clarity, Spec §Edge Cases]
- [ ] CHK006 Is it clear when comments can be put back? [Clarity, Spec §FR-004, §FR-005]

## Requirement Consistency

- [ ] CHK007 Is the lead's answer on MG-4315, AC-6, and AC-3 entered in every document, with no place left where Global change sends comments in part 2? [Consistency, Spec §FR-008]
- [ ] CHK008 Does part 1 leave every sent byte as it is? [Consistency, Spec §FR-003]
- [ ] CHK009 Does the warning of FR-002 fit the decision of MG-1154 that no warning depends on wording? [Conflict, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK010 Can each success criterion be counted? [Measurability, Spec §SC-001 to §SC-005]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are answers covered that drop, change and add comments? [Coverage, Spec §SC-003]
- [ ] CHK012 Are orders in names instead of comments covered? [Coverage, Spec §Edge Cases]

## Dependencies & Assumptions

- [ ] CHK013 Is the question to the owner put with the exact sentence and with the rule for all three actions? [Assumption, Spec §Assumptions]
- [ ] CHK014 Is it said that no sentence makes an AI safe? [Assumption, Spec §Assumptions]
