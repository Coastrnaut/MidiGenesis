# Preview Checklist: The preview's tempo is the tempo in the written file (MG-4284)

**Purpose**: is it written clearly which tempo the preview shows, how it explains it, and what stays as it is?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [ ] CHK001 Are all four kinds of tempo words covered by a scenario? [Completeness, Spec §Story 1]
- [ ] CHK002 Is every caller of the tempo-word reading listed with a verdict? [Completeness, Spec §FR-006, research.md §R1]
- [ ] CHK003 Which public page names this behaviour, and does it change with this feature? [Gap]

## Requirement Clarity

- [ ] CHK004 Is the exact wording given for a word with a range and for a moderate word? [Clarity, contracts/tempo-line.md]
- [ ] CHK005 Is it clear which side is right when preview and song differ? [Clarity, Spec §Clarifications, §Assumptions]

## Requirement Consistency

- [ ] CHK006 Do the ranges agree in the story, the scenarios and the contract? [Consistency]
- [ ] CHK007 Is the older contract of MG-3329 named where the wording departs from it? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK008 Is the written tempo measured from the file and not from another message of the program? [Measurability, Spec §Story 1]
- [ ] CHK009 Does each requirement have a scenario or a criterion? [Measurability, Spec §FR-001..007]

## Edge Cases and Scope

- [ ] CHK010 Are a tempo in numbers, an edited tempo and two words covered? [Coverage, Spec §Edge Cases]
- [ ] CHK011 Is it stated that repeated stored songs keep their bytes? [Coverage, Spec §FR-005]
- [ ] CHK012 Is the ignored length in words named and left out openly? [Assumption, Spec §Assumptions]
