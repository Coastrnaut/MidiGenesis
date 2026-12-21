# Role Label Requirements Checklist: Generation specialists' requests carry their role label

**Purpose**: Validate the quality of the MG-3843 requirements (label coverage, byte-identity, mock-only, planted fault)
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean code is done.

## Requirement Completeness

- [ ] CHK001 - Are all five generation specialist roles named exactly as their role labels? [Completeness, Spec §US1 scenario 1]
- [ ] CHK002 - Is the label required on every tool-loop turn as well as the single request? [Completeness, Spec §FR-001]
- [ ] CHK003 - Is the provider record's role requirement stated separately from the request label? [Completeness, Spec §FR-002]

## Requirement Clarity

- [ ] CHK004 - Is "found by label" defined so that no other clue (prompt text) may be used? [Clarity, Spec §US1 scenario 3, Clarifications]
- [ ] CHK005 - Is the exact summary line that proves attribution given? [Clarity, Spec §US1 scenario 3]

## Requirement Consistency

- [ ] CHK006 - Is the out-of-scope set (review specialists) consistent with the five in-scope roles? [Consistency, Spec §Assumptions]
- [ ] CHK007 - Is the "caller's label wins" rule consistent with MG-833? [Consistency, Spec §Edge Cases, Assumptions]

## Acceptance Criteria Quality

- [ ] CHK008 - Are the success criteria countable (0 empty labels, 1 of 1 planted)? [Measurability, Spec §SC-001, SC-003]
- [ ] CHK009 - Is the CTest name of the check stated? [Traceability, Spec §SC-004]

## Non-Functional Requirements

- [ ] CHK010 - Is byte-identity of sent bytes, songs, proposals and saved outputs required? [Coverage, Spec §FR-004, Edge Cases]
- [ ] CHK011 - Is the mock-only, zero-cost rule stated? [Coverage, Spec §FR-006]
- [ ] CHK012 - Is it stated that the label is never sent to a provider (privacy)? [Coverage, Spec §FR-004]

## Edge Case Coverage

- [ ] CHK013 - Are the not-a-specialist, analysis-only and offline cases specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Is the planted-fault behaviour (what is reported) specified? [Exception Flow, Spec §US2]

## Dependencies & Assumptions

- [ ] CHK015 - Is the predecessor MG-833 and its passed state recorded? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
