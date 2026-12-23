# Credentials Checklist: A credential in a tool result is hidden like one in a tool call (MG-4297)

**Purpose**: is it specified so that no pasted credential goes out or is kept, and no music is damaged?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write the
specification judges them.

## Requirement Completeness

- [ ] CHK001 Are all places named at which a tool answer or an AI answer is sent or kept? [Completeness, Spec §FR-001, §FR-003]
- [ ] CHK002 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-009, §Assumptions]
- [ ] CHK003 Is it said which way out is not covered here, and which id covers it? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [ ] CHK004 Is the list of names complete, and is it said why `token` is not in it? [Clarity, Spec §FR-002, data-model.md]
- [ ] CHK005 Is each kind of value defined, `null` too? [Clarity, Spec §FR-001, §Edge Cases]

## Requirement Consistency

- [ ] CHK006 Do FR-005 (every text) and FR-006 (unchanged bytes) go together for approved plans? [Consistency, Spec §Assumptions]
- [ ] CHK007 Does FR-003 agree with the going on of a task from an older record? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [ ] CHK008 Can the 24 values of SC-001 be listed one by one? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [ ] CHK009 Is the real way a credential gets into a song, by pasting, covered from the person's side? [Coverage, Spec §US1]
- [ ] CHK010 Is a shortened answer covered? [Coverage, Spec §FR-004]
- [ ] CHK011 Are words such as "secret" in a title kept apart from fields? [Coverage, Spec §US3]

## Dependencies & Assumptions

- [ ] CHK012 Is it said that the search can miss unusual forms? [Assumption, Spec §FR-009]
