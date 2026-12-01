# Promotion Requirements Quality Checklist: MG-388 Candidate promotion

**Purpose**: Reviewer-owned unit tests for the MG-388 requirements (candidate hash retained, main untouched until
accepted, lock/revision invariants, human control, privacy, keyboard access, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation
is complete. `/speckit-implement` reads these markers but never changes them. Depth: standard; audience: lead reviewer.

## Requirement Completeness

- [x] CHK001 - Are both promotion targets (named alternative and staged patch) specified with their outcomes? [Completeness, Spec §FR-001, FR-002]
- [x] CHK002 - Is "validated candidate" defined in terms the implementation can check? [Clarity, Spec §Clarifications]
- [x] CHK003 - Is what "retained" means for the candidate hash stated for both paths? [Completeness, Spec §FR-004]
- [x] CHK004 - Are the records written by an alternative promotion (branch, name, decision, record) enumerated? [Completeness, Spec §Clarifications]

## Requirement Clarity and Consistency

- [x] CHK005 - Is "main untouched until accepted" defined for every branch other than the new alternative or accepted target? [Clarity, Spec §FR-005]
- [x] CHK006 - Is the decision kind for an accepted patch consistent with MG-387 history search? [Consistency, Spec §Assumptions]
- [x] CHK007 - Are name rules for the alternative and version consistent with MG-380/MG-381? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK008 - Are SC-001..SC-004 measurable (identity equality, head tokens, nothing written, parent count)? [Measurability, Spec §Success Criteria]
- [x] CHK009 - Does every listed error state have a refusal requirement that writes nothing? [Coverage, Spec §SC-003]

## Scenario and Edge Coverage

- [x] CHK010 - Are stale target, locked material and unresolved conflicts covered for acceptance? [Exception Flow, Spec §FR-003]
- [x] CHK011 - Are double promotion, already-contained candidates and rejected candidates addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK012 - Is persistence across reopen required for the alternative path? [Recovery, Spec §User Story 1]

## Non-Functional, Privacy and Human Control

- [x] CHK013 - Is it stated that only the person promotes or accepts and assistants cannot? [Human control, Spec §FR-006]
- [x] CHK014 - Is the absence of prompts, transcripts and credentials in promotion records stated? [Privacy, Spec §NFR-002]
- [x] CHK015 - Are keyboard access and listing content of the studio promotion flow specified? [Accessibility, Spec §FR-008]
- [x] CHK016 - Is "no migration, Qt-free core, service-only writes" stated? [Constraint, Spec §NFR-001]

## Notes

- Generated 2026-12-01 by the feature agent; all items left unchecked for the lead's review.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; automated evidence only; MG-388 implement skill ran after the code was written (noted in its evidence); payload compression deferred
