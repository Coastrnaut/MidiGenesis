# Texts Checklist: The program's own texts tell the truth (MG-4283)

**Purpose**: is it written clearly which texts change, to what, on which evidence, and which are left alone?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [ ] CHK001 Does each of the 10 texts have a requirement, a new wording and a check? [Completeness, Spec §FR-001..007, §FR-009..011, contracts/texts.md]
- [ ] CHK002 Is the evidence for each fault given with its place? [Completeness, research.md §R1]
- [ ] CHK003 Which public page names this behaviour, and does it change with this feature? [Completeness, research.md §R3, §R4]

## Requirement Clarity

- [ ] CHK004 Is it clear for each unknown name whether 2 or 5 is meant? [Clarity, Spec §FR-001]
- [ ] CHK005 Is the word "offline" replaced by a statement that names the exceptions? [Clarity, Spec §FR-002]
- [ ] CHK006 Are all four cases of the SOUND warning told apart? [Clarity, Spec §Story 3]

## Requirement Consistency

- [ ] CHK007 Do the exceptions in the table, the clarification and the contract name the same commands? [Consistency]
- [ ] CHK008 Do the texts promise nothing that another requirement excludes? [Consistency, Spec §SC-003]

## Acceptance Criteria Quality

- [ ] CHK009 Can each text be judged by comparing it with what the program does? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK010 Does each requirement have a scenario or a criterion? [Measurability, Spec §FR-001..011]

## Edge Cases and Scope

- [ ] CHK011 Are the beginnings that other programs look for named as fixed? [Coverage, Spec §Edge Cases]
- [ ] CHK012 Are the consent wording and the texts for an AI excluded, and wrong copies there listed? [Coverage, Spec §FR-008, research.md §R4]
- [ ] CHK013 Is the reason given for each item that was left out? [Assumption, Spec §Assumptions, research.md §R3]
