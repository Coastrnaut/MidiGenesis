# Requirements Quality Checklist: MG-510 Candidate export

**Purpose**: Reviewer-owned audit of the requirements (not the implementation) for exporting candidates and alternatives
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. Generated items are left unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 - Are all manifest fields that tie files to the exact version enumerated? [Completeness, Spec §FR-003, US2/AC1]
- [ ] CHK002 - Are the exact file names written per format combination specified? [Completeness, Clarifications]
- [ ] CHK003 - Is the bundle content (entries and inner manifest) specified? [Completeness, Spec §US2/AC3]
- [ ] CHK004 - Are verification outcomes (missing, altered, unsafe names) specified? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 - Is "never overwrite" defined as a guarantee with the mechanism's limits stated (fallback race window)? [Clarity, Spec §FR-005, Clarifications]
- [ ] CHK006 - Is "workspace unchanged" defined by concrete observables? [Clarity, Clarifications]
- [ ] CHK007 - Is the WAV render's nature (built-in preview, instrument set) stated so it is not mistaken for a production render? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [ ] CHK008 - Is the "no overwrite without consent" brief consistent with the non-goal of offering consent-based overwrite? [Consistency, Clarifications, Non-goals]
- [ ] CHK009 - Are candidate/origin manifest fields consistent with MG-363 records and MG-507 origins? [Consistency, Spec §US1/AC2]

## Acceptance Criteria Quality

- [ ] CHK010 - Can SC-001..SC-003 be verified objectively (counters, digests, byte equality of existing files)? [Measurability, Spec §SC-001..SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Are collision, part-way failure and tamper scenarios covered? [Coverage, Spec §US3, US2/AC2]
- [ ] CHK012 - Are unsafe base names, missing folders and mismatched content identity covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Are exports of non-candidate versions (main, person's alternative, named version) addressed? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK014 - Are privacy limits on exported files stated (no paths, credentials, prompts, e-mail)? [Non-Functional, Spec §NFR-002]
- [ ] CHK015 - Is "no network, no downloads" stated for rendering? [Non-Functional, Spec §NFR-001]
- [ ] CHK016 - Are keyboard access and plain-text reporting specified for the studio entry? [Accessibility, Spec §FR-007]
- [ ] CHK017 - Is a bound for long renders stated? [Non-Functional, Spec §Edge Cases]

## Dependencies and Evidence

- [ ] CHK018 - Are dependencies on the SMF writer, renderer and container format named? [Dependency, Spec §Design basis]
- [ ] CHK019 - Are evidence expectations recorded? [Traceability, Spec §NFR-003]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
