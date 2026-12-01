# Requirements Quality Checklist: MG-511 Comparison journey

**Purpose**: Reviewer-owned audit of the requirements (not the implementation) for the comparison phase gate
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. Generated items are left unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Are all journey steps (compare, listen, prefer, revise, rank, decide, export, restart) enumerated with the feature each one exercises? [Completeness, Spec §US1, FR-001]
- [x] CHK002 - Is "exact candidate bytes" defined by the concrete stored items compared (record, patch, version)? [Completeness, Clarifications]
- [x] CHK003 - Are the "approvals" compared enumerated (decision rows, branches, origin, rejection, browser statuses)? [Completeness, Spec §FR-004]
- [x] CHK004 - Are the "user preferences" compared enumerated (annotations, choices, resets, revision requests, ranking inputs, view preference)? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 - Is "listen" scoped to a logical A/B plan with no listening claim? [Clarity, Spec §NFR-001]
- [x] CHK006 - Is "resume after restart" defined as a full close/reopen of a real song file plus a read-only reopen? [Clarity, Spec §US2]

## Requirement Consistency

- [x] CHK007 - Is the "main changes exactly once" criterion consistent with the partial acceptance step and the alternative step? [Consistency, Spec §SC-003]
- [x] CHK008 - Are the covered features consistent with what was actually merged (MG-497..506) and the divergences recorded? [Consistency, Clarifications, FR-007]

## Acceptance Criteria Quality

- [x] CHK009 - Can SC-001..SC-003 be verified objectively by equality of captured fingerprints and counts? [Measurability, Spec §SC-001..SC-003]

## Scenario and Edge Case Coverage

- [x] CHK010 - Are base-moved candidates after a partial acceptance addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK011 - Is the journey required to hold with transcripts disabled? [Coverage, Spec §Edge Cases]
- [x] CHK012 - Are read-only refusals after reopen specified? [Coverage, Spec §FR-006]

## Non-Functional Requirements

- [x] CHK013 - Is "no provider contact, no attempt rows" stated for the journey and the reopen? [Non-Functional, Spec §FR-006, SC-002]
- [x] CHK014 - Is the status of studio access (panels, keyboard) for the journey stated, with gaps as divergences? [Accessibility, Spec §FR-007]
- [x] CHK015 - Is the mock labelling of scripted candidates required? [Non-Functional, Spec §NFR-001]

## Dependencies and Evidence

- [x] CHK016 - Are the dependencies on the merged features named with the merge recorded? [Dependency, Clarifications]
- [x] CHK017 - Are evidence and divergence notes required? [Traceability, Spec §NFR-002, FR-007]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; automated evidence only; owner-pending human checks labelled; divergences recorded in each feature's evidence
