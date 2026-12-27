# Prompts Checklist: The texts for the AI say which directions change the notes

**Purpose**: Quality of the requirements for the corrected texts, versions, the check of answers and replay
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer finds the requirement well written; it does not mean that the code is finished.

## Requirement Completeness

- [x] CHK001 Is every registered text that needs a correction listed? [Completeness, Spec §FR-001] - FR-001 lists six, plus the melody part's rules for FR-003; data-model.md has the table
- [x] CHK002 Are the uses that truly have no effect named? [Completeness, Spec §FR-002] - FR-002: FOLLOW TRACK and FOLLOW HARMONY on an engine track
- [x] CHK003 Is the text version of the plan from a song spec, and how it is chosen, specified? [Completeness, Spec §FR-007] - FR-007 and contract point 5

## Requirement Clarity

- [x] CHK004 Is it defined which sentence counts as calling a direction without effect? [Clarity, Spec §SC-001] - contracts/prompt-versions.md, last paragraph
- [x] CHK005 Is it stated what may differ between an older text and its correction? [Clarity, Spec §FR-004] - FR-004: only FR-001 to FR-003
- [x] CHK006 Are the numbers of the new versions and what each one corrects stated? [Clarity, Spec §FR-006] - FR-006 and the second table of data-model.md

## Requirement Consistency

- [x] CHK007 Do the text and the check of a plan from a song spec allow the same statements? [Consistency, Spec §FR-009] - FR-009 and contract point 6 use the same two exceptions
- [x] CHK008 Do the requirements for the default version agree in all places? [Consistency, Spec §FR-006, §FR-007] - FR-006 version 2, FR-007 version 1 of another text; Clarifications agree

## Acceptance Criteria Quality

- [x] CHK009 Can the unchanged older texts be measured? [Measurability, Spec §SC-003] - SC-003: 100% of the hashes
- [x] CHK010 Is there a number for the directions that must change the music? [Measurability, Spec §SC-002] - SC-002: 4 of 4
- [x] CHK011 Is a planted fault named for each acceptance criterion of the ledger? [Measurability, Spec §SC-005] - SC-005 names the four

## Scenario and Edge Case Coverage

- [x] CHK012 Is the check of a plan repaired by hand specified? [Coverage, Spec §Edge Cases] - Clarifications and Edge Cases: as today
- [x] CHK013 Is an unknown version number addressed? [Edge Case, Spec §Edge Cases] - Edge Cases, first point; contract point 1
- [x] CHK014 Is DEVELOPMENT, which the kit rules never checked, addressed? [Coverage, Spec §Edge Cases] - Edge Cases, last point

## Non-Functional Requirements and Assumptions

- [x] CHK015 Is the size limit of the complete text a number? [Non-Functional, Spec §FR-011] - FR-011: 13,600 bytes
- [x] CHK016 Are requests to a provider and claims about quality excluded? [Scope, Spec §FR-012] - FR-012
- [x] CHK017 Is the state of the plan language reference stated as an assumption? [Assumption, Spec §Assumptions] - Assumptions, second point
