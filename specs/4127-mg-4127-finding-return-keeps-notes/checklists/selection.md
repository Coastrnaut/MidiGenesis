# Selection Return Checklist: MG-4127

**Purpose**: Unit tests for the requirements of the selection kept on return from a finding
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement written well; it says nothing about the code.

## Requirement Completeness

- [ ] CHK001 Is the moment the notes are remembered stated (when a finding is opened)? [Completeness, Spec §FR-001]
- [ ] CHK002 Is it stated which remembered notes come back (those that still exist and can be edited)? [Completeness, Spec §FR-002]
- [ ] CHK003 Is the drop of notes by a change of edited tracks required to be announced? [Completeness, Spec §FR-004]
- [ ] CHK004 Is the restored selection required to reach the shared selection and the inspector? [Completeness, Spec §FR-008]
- [ ] CHK005 Is it stated that rested views remember no notes? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK006 Is "the person chose something new" defined without judgement (a held note not among the remembered ones)? [Clarity, Spec §FR-003]
- [ ] CHK007 Is "can be edited there" tied to the view returned to rather than to the finding's view? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK008 Do FR-003 and the clarification on the changed selection say the same thing? [Consistency, Spec §FR-003, Clarifications]
- [ ] CHK009 Is FR-006 (view state only) consistent with the new remembered notes (not stored)? [Consistency, Spec §FR-006, Key Entities]

## Acceptance Criteria Quality

- [ ] CHK010 Are SC-001..004 counted outcomes (2 of 2, 1 of 1, 0 differences, 0 undo steps)? [Measurability, Spec §SC-001..004]
- [ ] CHK011 Is the planted fault of AC-1 (scope change alone) named in the acceptance? [Acceptance Criteria, Spec §US1 scenario 4, SC-003]
- [ ] CHK012 Is each acceptance scenario reachable the person's way (the studio window, keys)? [Coverage, Spec §Assumptions]

## Scenario and Edge Case Coverage

- [ ] CHK013 Are the deleted note, deleted track, nothing selected, forward-then-back and nested openings covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Are the cases where nothing is dropped (same track, multi-track) covered? [Coverage, Spec §US2 scenario 2]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK015 Is "no song, undo or redo change" a requirement with a measure? [Completeness, Spec §FR-005, SC-004]
- [ ] CHK016 Is the MG-4126 dependency (AC-4) stated with how this branch stands toward it? [Dependency, Spec §Assumptions]
- [ ] CHK017 Is the out-of-scope part named (other track switches in focus mode still drop notes, only now visibly)? [Scope, Clarifications]
