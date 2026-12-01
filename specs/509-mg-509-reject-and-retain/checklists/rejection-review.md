# Requirements Quality Checklist: MG-509 Reject and retain

**Purpose**: Reviewer-owned audit of the requirements (not the implementation) for rejecting candidates without losing them
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. Generated items are left unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 - Are the stored fields of a rejection and of a restoration enumerated? [Completeness, Spec §FR-002, §FR-003]
- [ ] CHK002 - Is "material retained" defined by concrete observables (versions, branches, content unchanged)? [Completeness, Spec §SC-001]
- [ ] CHK003 - Are both explicit options (restore, cleanup) and the content of the cleanup preview specified? [Completeness, Spec §FR-005]
- [ ] CHK004 - Is the disposition history order (event order) specified? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 - Is "restore" unambiguously limited to withdrawing a rejection (not recovering removed material)? [Clarity, Spec §Assumptions]
- [ ] CHK006 - Is the reason length limit stated? [Clarity, Spec §FR-001]

## Requirement Consistency

- [ ] CHK007 - Is the choice of records over decision rows consistent with MG-389's pinning rule and justified? [Consistency, Spec §Assumptions, Clarifications]
- [ ] CHK008 - Is the interaction with MG-507 promotion and MG-508 partial acceptance of rejected candidates stated? [Consistency, Clarifications]
- [ ] CHK009 - Are guided-mode rejections (MG-454) left unchanged and still marked? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK010 - Can SC-001..SC-003 be verified objectively (byte identity, order, exact plan)? [Measurability, Spec §SC-001..SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Are double reject, restore without rejection and restore after cleanup covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 - Are concurrent decisions from two windows addressed? [Coverage, Clarifications]
- [ ] CHK013 - Is the reopen (durability) scenario specified? [Coverage, Spec §US1]

## Non-Functional Requirements

- [ ] CHK014 - Is "no automatic deletion or expiry" stated as a non-goal? [Non-Functional, Spec §Non-goals]
- [ ] CHK015 - Are privacy limits on the records stated? [Non-Functional, Spec §NFR-002]
- [ ] CHK016 - Are keyboard access and text presentation of options specified? [Accessibility, Spec §FR-008]
- [ ] CHK017 - Is the absence of network or provider activity stated? [Non-Functional, Spec §NFR-001, Non-goals]

## Dependencies and Evidence

- [ ] CHK018 - Is the MG-389 regression (eligibility unchanged, rejection marks added) required? [Dependency, Spec §FR-006]
- [ ] CHK019 - Are evidence expectations recorded? [Traceability, Spec §NFR-003]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
