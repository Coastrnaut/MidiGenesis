# Requirements Quality Checklist: MG-510 Candidate export

**Purpose**: Reviewer-owned audit of the requirements (not the implementation) for exporting candidates and alternatives
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. Generated items are left unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Are all manifest fields that tie files to the exact version enumerated? [Completeness, Spec §FR-003, US2/AC1]
- [x] CHK002 - Are the exact file names written per format combination specified? [Completeness, Clarifications]
- [x] CHK003 - Is the bundle content (entries and inner manifest) specified? [Completeness, Spec §US2/AC3]
- [x] CHK004 - Are verification outcomes (missing, altered, unsafe names) specified? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 - Is "never overwrite" defined as a guarantee with the mechanism's limits stated (fallback race window)? [Clarity, Spec §FR-005, Clarifications]
- [x] CHK006 - Is "workspace unchanged" defined by concrete observables? [Clarity, Clarifications]
- [x] CHK007 - Is the WAV render's nature (built-in preview, instrument set) stated so it is not mistaken for a production render? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK008 - Is the "no overwrite without consent" brief consistent with the non-goal of offering consent-based overwrite? [Consistency, Clarifications, Non-goals]
- [x] CHK009 - Are candidate/origin manifest fields consistent with MG-363 records and MG-507 origins? [Consistency, Spec §US1/AC2]

## Acceptance Criteria Quality

- [x] CHK010 - Can SC-001..SC-003 be verified objectively (counters, digests, byte equality of existing files)? [Measurability, Spec §SC-001..SC-003]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are collision, part-way failure and tamper scenarios covered? [Coverage, Spec §US3, US2/AC2]
- [x] CHK012 - Are unsafe base names, missing folders and mismatched content identity covered? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Are exports of non-candidate versions (main, person's alternative, named version) addressed? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK014 - Are privacy limits on exported files stated (no paths, credentials, prompts, e-mail)? [Non-Functional, Spec §NFR-002]
- [x] CHK015 - Is "no network, no downloads" stated for rendering? [Non-Functional, Spec §NFR-001]
- [x] CHK016 - Are keyboard access and plain-text reporting specified for the studio entry? [Accessibility, Spec §FR-007]
- [x] CHK017 - Is a bound for long renders stated? [Non-Functional, Spec §Edge Cases]

## Dependencies and Evidence

- [x] CHK018 - Are dependencies on the SMF writer, renderer and container format named? [Dependency, Spec §Design basis]
- [x] CHK019 - Are evidence expectations recorded? [Traceability, Spec §NFR-003]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; automated evidence only; owner-pending human checks labelled; divergences recorded in each feature's evidence
