# Design System Requirements Quality Checklist: MG-312

**Purpose**: Unit tests for the MG-312 requirements
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; generated unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 - Are all three themes required to define the same colour token set? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the complete set of allowed foreground/background pairs required to be declared rather than inferred? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is a focus-ring token with a contrast requirement against adjacent surfaces specified? [Gap, Spec §FR-011]
- [ ] CHK004 - Are reduced-motion values required for every motion token? [Gap, Spec §FR-012]
- [ ] CHK005 - Are all ten status tokens enumerated with label, icon and colour? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK006 - Are contrast thresholds stated per pair kind and per theme (including 7:1 for high-contrast text)? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is the CVD simulation method and minimum separation quantified? [Clarity, Spec §Clarifications, §SC-002]
- [ ] CHK008 - Is "original icon" defined with checkable rules? [Clarity, Spec §Clarifications]
- [ ] CHK009 - Is the stable-ID-to-colour rule stated precisely (ID mod 12)? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK010 - Do status labels match the MG-310 glossary labels (Saved, Saving, Not saved, Save failed, Draft, Accepted, Proposal, Uncertain, Lock)? [Consistency, Spec §FR-006]
- [ ] CHK011 - Are minimum text size (12 px) and minimum target size (24 px) consistent with MG-311 wireframe rules? [Consistency, Spec §FR-003, §FR-004]

## Acceptance Criteria Quality

- [ ] CHK012 - Are SC-001..SC-004 computable without human judgement? [Measurability, Spec §SC-001..SC-004]

## Scenario and Edge Cases

- [ ] CHK013 - Is the treatment of disabled text (exempt but never meaningful) defined? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Is precedence defined when the operating-system contrast theme is active? [Edge Case, Spec §Edge Cases, §FR-008]
- [ ] CHK015 - Is the palette behaviour for songs with more than 12 tracks defined (colour repeats, number label and pattern disambiguate)? [Gap, Spec §FR-013]

## Non-Functional and Evidence

- [ ] CHK016 - Is it explicit that computed ratios are design targets and not a conformance claim? [Assumption, Spec §Assumptions]
- [ ] CHK017 - Is the provenance of palette values (own search, not copied) stated? [Traceability, Spec §Assumptions]

## Notes

- Gaps resolved in the spec by adding FR-011 (focus ring 3:1 against window and base surfaces in every theme), FR-012 (reduced-motion values = 0 ms) and FR-013 (more than 12 tracks: colours repeat; pattern index = (ID div 12) mod 4 plus number label disambiguate).
