# Design System Requirements Quality Checklist: MG-312

**Purpose**: Unit tests for the MG-312 requirements
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Are all three themes required to define the same colour token set? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the complete set of allowed foreground/background pairs required to be declared rather than inferred? [Completeness, Spec §FR-002]
- [x] CHK003 - Is a focus-ring token with a contrast requirement against adjacent surfaces specified? [Gap, Spec §FR-011]
- [x] CHK004 - Are reduced-motion values required for every motion token? [Gap, Spec §FR-012]
- [x] CHK005 - Are all ten status tokens enumerated with label, icon and colour? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK006 - Are contrast thresholds stated per pair kind and per theme (including 7:1 for high-contrast text)? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is the CVD simulation method and minimum separation quantified? [Clarity, Spec §Clarifications, §SC-002]
- [x] CHK008 - Is "original icon" defined with checkable rules? [Clarity, Spec §Clarifications]
- [x] CHK009 - Is the stable-ID-to-colour rule stated precisely (ID mod 12)? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK010 - Do status labels match the MG-310 glossary labels (Saved, Saving, Not saved, Save failed, Draft, Accepted, Proposal, Uncertain, Lock)? [Consistency, Spec §FR-006]
- [x] CHK011 - Are minimum text size (12 px) and minimum target size (24 px) consistent with MG-311 wireframe rules? [Consistency, Spec §FR-003, §FR-004]

## Acceptance Criteria Quality

- [x] CHK012 - Are SC-001..SC-004 computable without human judgement? [Measurability, Spec §SC-001..SC-004]

## Scenario and Edge Cases

- [x] CHK013 - Is the treatment of disabled text (exempt but never meaningful) defined? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is precedence defined when the operating-system contrast theme is active? [Edge Case, Spec §Edge Cases, §FR-008]
- [x] CHK015 - Is the palette behaviour for songs with more than 12 tracks defined (colour repeats, number label and pattern disambiguate)? [Gap, Spec §FR-013]

## Non-Functional and Evidence

- [x] CHK016 - Is it explicit that computed ratios are design targets and not a conformance claim? [Assumption, Spec §Assumptions]
- [x] CHK017 - Is the provenance of palette values (own search, not copied) stated? [Traceability, Spec §Assumptions]

## Notes

- Gaps resolved in the spec by adding FR-011 (focus ring 3:1 against window and base surfaces in every theme), FR-012 (reduced-motion values = 0 ms) and FR-013 (more than 12 tracks: colours repeat; pattern index = (ID div 12) mod 4 plus number label disambiguate).
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; doc artefacts cross-checked against their checker output (0 defects) and the source code they reference.
