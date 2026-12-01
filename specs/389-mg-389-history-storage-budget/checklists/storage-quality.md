# Storage Budget Requirements Quality Checklist: MG-389 History storage budget

**Purpose**: Reviewer-owned unit tests for the MG-389 requirements (no implicit deletion, warnings, explicit cleanup,
revision invariants, privacy, keyboard access, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation
is complete. `/speckit-implement` reads these markers but never changes them. Depth: standard; audience: lead reviewer.

## Requirement Completeness

- [x] CHK001 - Are the measured quantities (per-kind totals, referenced, stored, shared, growth per version) each defined? [Completeness, Spec §FR-001, FR-002]
- [x] CHK002 - Is the default budget and warning threshold stated with numbers? [Completeness, Spec §FR-003]
- [x] CHK003 - Is every reference that makes a candidate ineligible enumerated? [Completeness, Spec §FR-006]
- [x] CHK004 - Is the content of the cleanup record specified? [Completeness, Spec §FR-008]

## Requirement Clarity and Consistency

- [x] CHK005 - Is "no implicit deletion" stated as an absolute rule covering budget, timers and startup? [Clarity, Spec §FR-005]
- [x] CHK006 - Is the compression non-goal explained with its reason and owner follow-up? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is the candidate definition consistent with MG-388? [Consistency, Spec §Assumptions]
- [x] CHK008 - Is "freed bytes" distinguished from file size? [Clarity, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK009 - Are SC-001..SC-004 measurable with exact equalities? [Measurability, Spec §Success Criteria]
- [x] CHK010 - Do the warning levels have exact threshold definitions? [Measurability, Spec §FR-004]

## Scenario and Edge Coverage

- [x] CHK011 - Is a preview that no longer matches the workspace covered? [Exception Flow, Spec §FR-007]
- [x] CHK012 - Is content shared between a candidate and kept history protected? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Are read-only workspaces and assistant callers covered? [Coverage, Spec §Edge Cases, FR-009]
- [x] CHK014 - Is budget persistence across reopen required? [Recovery, Spec §User Story 2]

## Non-Functional, Privacy and Human Control

- [x] CHK015 - Is irreversibility and backup retention disclosed to the person before confirmation? [Human control, Spec §Edge Cases]
- [x] CHK016 - Are reports and records free of prompt or transcript content? [Privacy, Spec §NFR-001]
- [x] CHK017 - Are keyboard access and accessible names required for the storage window? [Accessibility, Gap]
- [x] CHK018 - Is service-only deletion stated as an architecture constraint? [Constraint, Spec §Data ownership]

## Notes

- Generated 2026-12-01 by the feature agent; all items left unchecked for the lead's review. CHK017 marks that the spec
  names the studio window only through FR-004; the plan adds the dialog with accessible names.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; automated evidence only; MG-388 implement skill ran after the code was written (noted in its evidence); payload compression deferred
