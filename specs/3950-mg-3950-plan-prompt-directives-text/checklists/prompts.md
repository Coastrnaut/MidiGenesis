# Prompts Checklist: The texts for the AI say which directions change the notes

**Purpose**: Quality of the requirements for the corrected texts, versions, the check of answers and replay
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer finds the requirement well written; it does not mean that the code is finished.

## Requirement Completeness

- [ ] CHK001 Is every registered text that needs a correction listed? [Completeness, Spec §FR-001]
- [ ] CHK002 Are the uses that truly have no effect named? [Completeness, Spec §FR-002]
- [ ] CHK003 Is the text version of the plan from a song spec, and how it is chosen, specified? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK004 Is it defined which sentence counts as calling a direction without effect? [Clarity, Spec §SC-001]
- [ ] CHK005 Is it stated what may differ between an older text and its correction? [Clarity, Spec §FR-004]
- [ ] CHK006 Are the numbers of the new versions and what each one corrects stated? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK007 Do the text and the check of a plan from a song spec allow the same statements? [Consistency, Spec §FR-009]
- [ ] CHK008 Do the requirements for the default version agree in all places? [Consistency, Spec §FR-006, §FR-007]

## Acceptance Criteria Quality

- [ ] CHK009 Can the unchanged older texts be measured? [Measurability, Spec §SC-003]
- [ ] CHK010 Is there a number for the directions that must change the music? [Measurability, Spec §SC-002]
- [ ] CHK011 Is a planted fault named for each acceptance criterion of the ledger? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [ ] CHK012 Is the check of a plan repaired by hand specified? [Coverage, Spec §Edge Cases]
- [ ] CHK013 Is an unknown version number addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is DEVELOPMENT, which the kit rules never checked, addressed? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements and Assumptions

- [ ] CHK015 Is the size limit of the complete text a number? [Non-Functional, Spec §FR-011]
- [ ] CHK016 Are requests to a provider and claims about quality excluded? [Scope, Spec §FR-012]
- [ ] CHK017 Is the state of the plan language reference stated as an assumption? [Assumption, Spec §Assumptions]
