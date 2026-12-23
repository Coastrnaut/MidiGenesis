# Consent Checklist: A consent counts only for the text the person saw (MG-4437)

**Purpose**: is it specified so that no yes outlives the text it was given for, and so that nobody is asked for nothing?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [ ] CHK001 Are all consents named that can outlive their text: AI verbs, Claude API, approved remote server, server on this computer, Connect Claude? [Completeness, Spec §FR-001, §FR-006]
- [ ] CHK002 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-010, §Assumptions]
- [ ] CHK003 Is it said what happens to a yes from an earlier version, for both kinds? [Completeness, Spec §FR-002, §FR-007]
- [ ] CHK004 Is it said that no word of a consent changes? [Completeness, Spec §FR-009]

## Requirement Clarity

- [ ] CHK005 Is it clear which parts of the question are no change of the text, and why? [Clarity, Spec §FR-003, §Edge Cases]
- [ ] CHK006 Is it clear who is asked once more after this change, how often, and why? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [ ] CHK007 Do the rules for the two kinds of consent (fingerprint, number) go together, and is it explained why they differ? [Consistency, Spec §Clarifications, §Assumptions]
- [ ] CHK008 Do FR-007 and FR-008 go together: old files read as number 1, new files byte for byte the same? [Consistency, Spec §FR-007, §FR-008]

## Acceptance Criteria Quality

- [ ] CHK009 Can every criterion be counted without judgement? [Measurability, Spec §SC-001..004]
- [ ] CHK010 Does each requirement have a scenario, a criterion or a named document? [Measurability, Spec §FR-001..011]

## Edge Case Coverage

- [ ] CHK011 Are the unreadable yes, the imported yes and the note about the server's own log covered? [Coverage, Spec §Edge Cases]
- [ ] CHK012 Is the limit of the watching test stated? [Coverage, Spec §Assumptions]
