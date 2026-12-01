# Variant Ranking Requirements Quality Checklist: MG-506

**Purpose**: Reviewer audit of the MG-506 requirements (chosen criteria, unknowns visible, preferences with labels, diversity, reproducible explanations, no auto-accept, accessibility, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is done. Generated items are left unchecked.

## Requirement Completeness

- [x] CHK001 - Are all criterion kinds (metric objectives, choices, variety) and their parameter limits specified? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the content of a row explanation enumerated (criteria, weights, values, known share, similarity, penalty, unknowns)? [Completeness, Spec §FR-008]
- [x] CHK003 - Are the inputs of the reproducibility fingerprint listed? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK004 - Is the relevance formula (weighted mean of known values) stated precisely? [Clarity, Spec §FR-004]
- [x] CHK005 - Is the diversity rule stated as a formula with its parameter range? [Clarity, Spec §FR-006, §Clarifications]
- [x] CHK006 - Is the conversion of choices to a 0..1 value defined, including uncompared candidates? [Clarity, Spec §FR-003, §Clarifications]
- [x] CHK007 - Are tie-breaks deterministic and stated? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK008 - Is "without hiding unknowns" consistent across relevance, placement and explanations? [Consistency, Spec §FR-004, §FR-005]
- [x] CHK009 - Is "no forced auto-accept" consistent with the panel having no approval control? [Consistency, Spec §FR-009, §FR-010]

## Acceptance Criteria Quality

- [x] CHK010 - Is an independent oracle for values and order required? [Measurability, Spec §SC-001]
- [x] CHK011 - Is reproducibility required across a reopen? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are refusal cases (count, duplicates, different tasks, no criterion, bad metric/weight/band/variety) listed? [Coverage, Spec §Edge Cases]
- [x] CHK013 - Is the case "no recorded choices" defined as unknown, not zero? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is the case "no criterion known for a candidate" defined? [Edge Case, Spec §FR-004]
- [x] CHK015 - Is unknown similarity (no fingerprint) addressed? [Edge Case, Spec §FR-006]

## Non-Functional Requirements

- [x] CHK016 - Are determinism, no network and a measured performance expectation stated? [Non-functional, Spec §NFR-001, §NFR-002]
- [x] CHK017 - Are keyboard access and spoken names required for the panel? [Accessibility, Spec §FR-010, §SC-005]

## Dependencies, Regression and Evidence

- [x] CHK018 - Are the reused objective scale, preference model and fingerprint similarity named as unchanged with their tests as regression proof? [Regression, Spec §Assumptions]
- [x] CHK019 - Is it required that ranking writes no version, head, decision or event? [Coverage, Spec §FR-009, §SC-004]

## Notes

- Agent review pass 2026-12-01: no gaps requiring spec changes. Items left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; measured metrics with uncertainty, no aggregate score; mock providers only; panels undocked pending MG-511 journey
