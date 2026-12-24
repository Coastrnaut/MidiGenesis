# Text Truth Requirements Checklist: Storage cleanup says what it deletes

**Purpose**: Unit tests for the requirements of MG-4609
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means an outside reader judged the requirement text good enough. The writer left every box open.

## Requirement Completeness

- [ ] CHK001 - Are all four wrong sentences named with their page lines? [Completeness, Spec §Facts]
- [ ] CHK002 - Does the new wording name what is removed (version, draft branch, content) and what never is? [Completeness, Spec §Clarifications]
- [ ] CHK003 - Is the search for repeats on other pages required, with the phrases to search for? [Coverage, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK004 - Is "content only that candidate used" clear to a reader without knowing the store? [Clarity, Spec §Clarifications]
- [ ] CHK005 - Is the list of refusal reasons in the new wording the same as the code's list? [Clarity, Spec §Facts]

## Requirement Consistency

- [ ] CHK006 - Do the new sentences agree with the dialog's "permanent" line and the partly-merged paragraph? [Consistency, Spec §Facts, §Edge Cases]
- [ ] CHK007 - Is "behaviour unchanged" consistent with every requirement? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [ ] CHK008 - Is the pinning test defined so that a behaviour change or a text change turns it red? [Measurability, Spec §FR-005]
- [ ] CHK009 - Is the planted fault tied to that test? [Measurability, Spec §SC-002]

## Owner Gate

- [ ] CHK010 - Is the dialog sentence written out in full and marked as waiting for the owner? [Gap, Spec §FR-003]
- [ ] CHK011 - Is it stated which part of AC-1 stays open until the owner answers? [Gap, Spec §Clarifications]

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
