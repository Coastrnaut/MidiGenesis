# Requirements Quality Checklist: MG-508 Selective acceptance

**Purpose**: Reviewer-owned audit of the requirements (not the implementation) for accepting part of a candidate
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. Generated items are left unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 - Are the selection dimensions (tracks, bar range, chords, sections) and their defaults fully specified? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is every unsafe category enumerated with its plain reason (conflict, moved outside, chord dependency, nothing)? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is the content of the stored decision specified (candidate, content identity, selection, preview identity)? [Completeness, Spec §FR-005]
- [ ] CHK004 - Is the bar-to-time mapping defined, including meter changes? [Completeness, Clarifications]

## Requirement Clarity

- [ ] CHK005 - Is "exact result" defined by a measurable identity comparison and an independent expectation? [Clarity, Spec §SC-001, Clarifications]
- [ ] CHK006 - Is the rule for notes sustaining past the selection end unambiguous? [Clarity, Spec §Edge Cases]
- [ ] CHK007 - Is the chord dependency rule's conservativeness and override stated? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [ ] CHK008 - Is the "no merge parent" decision consistent with MG-388 promotion (which does add one) and justified? [Consistency, Clarifications]
- [ ] CHK009 - Are error codes consistent with MG-384/MG-388 codes reused by the preview? [Consistency, Spec §Error states]

## Acceptance Criteria Quality

- [ ] CHK010 - Can SC-002 ("100% of listed unsafe cases refused, nothing stored") be verified objectively? [Measurability, Spec §SC-002]
- [ ] CHK011 - Is SC-003 (remaining changes still acceptable) testable with a concrete scenario? [Measurability, Spec §US1]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are stale target and mismatched confirmation scenarios covered? [Coverage, Spec §US3]
- [ ] CHK013 - Are locked material and plan changes covered as conflicts? [Coverage, Spec §US2]
- [ ] CHK014 - Are whole-song selections and out-of-range bars addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK015 - Is the absence of writes during preview stated as a requirement (not only a test)? [Non-Functional, Spec §FR-002]
- [ ] CHK016 - Are keyboard access and text-only presentation of preview and problems specified? [Accessibility, Spec §FR-008]
- [ ] CHK017 - Is privacy of the decision text stated? [Non-Functional, Spec §NFR-003]
- [ ] CHK018 - Is "no network, no provider request" stated? [Non-Functional, Spec §NFR-001, Non-goals]

## Dependencies and Evidence

- [ ] CHK019 - Are the reused MG-383/384/385/388 behaviours named as dependencies with no second merge implementation? [Dependency, Spec §NFR-002]
- [ ] CHK020 - Are the evidence expectations recorded? [Traceability, Spec §NFR-004]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
