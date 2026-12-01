# Requirements Quality Checklist: MG-509 Reject and retain

**Purpose**: Reviewer-owned audit of the requirements (not the implementation) for rejecting candidates without losing them
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. Generated items are left unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Are the stored fields of a rejection and of a restoration enumerated? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK002 - Is "material retained" defined by concrete observables (versions, branches, content unchanged)? [Completeness, Spec §SC-001]
- [x] CHK003 - Are both explicit options (restore, cleanup) and the content of the cleanup preview specified? [Completeness, Spec §FR-005]
- [x] CHK004 - Is the disposition history order (event order) specified? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 - Is "restore" unambiguously limited to withdrawing a rejection (not recovering removed material)? [Clarity, Spec §Assumptions]
- [x] CHK006 - Is the reason length limit stated? [Clarity, Spec §FR-001]

## Requirement Consistency

- [x] CHK007 - Is the choice of records over decision rows consistent with MG-389's pinning rule and justified? [Consistency, Spec §Assumptions, Clarifications]
- [x] CHK008 - Is the interaction with MG-507 promotion and MG-508 partial acceptance of rejected candidates stated? [Consistency, Clarifications]
- [x] CHK009 - Are guided-mode rejections (MG-454) left unchanged and still marked? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK010 - Can SC-001..SC-003 be verified objectively (byte identity, order, exact plan)? [Measurability, Spec §SC-001..SC-003]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are double reject, restore without rejection and restore after cleanup covered? [Edge Case, Spec §Edge Cases]
- [x] CHK012 - Are concurrent decisions from two windows addressed? [Coverage, Clarifications]
- [x] CHK013 - Is the reopen (durability) scenario specified? [Coverage, Spec §US1]

## Non-Functional Requirements

- [x] CHK014 - Is "no automatic deletion or expiry" stated as a non-goal? [Non-Functional, Spec §Non-goals]
- [x] CHK015 - Are privacy limits on the records stated? [Non-Functional, Spec §NFR-002]
- [x] CHK016 - Are keyboard access and text presentation of options specified? [Accessibility, Spec §FR-008]
- [x] CHK017 - Is the absence of network or provider activity stated? [Non-Functional, Spec §NFR-001, Non-goals]

## Dependencies and Evidence

- [x] CHK018 - Is the MG-389 regression (eligibility unchanged, rejection marks added) required? [Dependency, Spec §FR-006]
- [x] CHK019 - Are evidence expectations recorded? [Traceability, Spec §NFR-003]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; automated evidence only; owner-pending human checks labelled; divergences recorded in each feature's evidence
