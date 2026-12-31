# Approval Checklist: Approving an AI plan keeps the edits that the person saved

**Purpose**: Review whether the requirements for approval, its stop reasons and the restart are complete, clear and consistent
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This checklist belongs to the outside judge. `[x]` means that the judge finds the requirement well written, not that the code is done.

## Requirement Completeness

- [ ] CHK001 Is it specified for every state of the Plan editor whether approval goes on or stops? [Completeness, Spec §FR-001, §FR-005, §FR-008]
- [ ] CHK002 Is a way on named for every reason to stop? [Completeness, Spec §FR-010]
- [ ] CHK003 Is it specified which records carry the AI plan's id and which stay as they are? [Completeness, Spec §FR-002]
- [ ] CHK004 Are all ways that put another plan into the editor listed? [Coverage, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 Is "comes from the AI plan in review" defined so that two readers decide each case alike? [Clarity, Spec §FR-001, §FR-004]
- [ ] CHK006 Is "saved last" defined for several saved plans? [Clarity, Spec §FR-006, Assumptions]
- [ ] CHK007 Are the visible texts given word for word? [Clarity, Spec §FR-008 to §FR-011]

## Requirement Consistency

- [ ] CHK008 Do the restart and the second Compose with AI follow one rule? [Consistency, Spec §FR-006, US3]
- [ ] CHK009 Is the rule for Edit plan consistent with the rule that the editor's content is kept? [Consistency, Spec §FR-006, §FR-007]
- [ ] CHK010 Does the spec agree with ruling 361 where it replaces an older sentence? [Conflict, Spec Assumptions]

## Acceptance Criteria Quality

- [ ] CHK011 Can "nothing is stored, started or sent" be measured? [Measurability, Spec §SC-002]
- [ ] CHK012 Can "keep the same stored bytes" be measured? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [ ] CHK013 Are the rejected, started and unreadable saved plans covered in the session and after a restart? [Coverage, Spec US2, Edge Cases]
- [ ] CHK014 Are the refused Save and the new plan request covered? [Edge Case, Spec Edge Cases]
- [ ] CHK015 Is the loss of another, unsaved plan through Compose with AI stated openly? [Edge Case, Spec Clarifications]

## Dependencies & Assumptions

- [ ] CHK016 Is the boundary to MG-3988 (tempo, metre, key) and MG-3987 clear? [Dependency, Spec §FR-009, Assumptions]
- [ ] CHK017 Is it justified that the command line isn't changed? [Assumption, Spec Assumptions]
