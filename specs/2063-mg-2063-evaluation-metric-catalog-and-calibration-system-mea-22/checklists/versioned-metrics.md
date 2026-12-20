# Versioned Metric Requirements Checklist (MG-2063)

**Purpose**: Unit tests for the requirements of the twelve new ids and the old-id freeze
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is each `_v2` id's difference from its old id stated in one sentence a reader can test? [Completeness, Spec §FR-001..FR-004]
- [x] CHK002 Is the scale used by the weighted chromaticism (which key, which notes) stated? [Gap, Spec §FR-005]
- [x] CHK003 Are unknown rules stated for every new id, including the all-unknown lead case? [Completeness, Spec §FR-001..FR-005, §Clarifications]
- [x] CHK004 Is the confidence of the aggregated melody ids defined? [Completeness, Spec §Clarifications]
- [x] CHK005 Are the "held note" and "chordal part" cases of the voice pairing defined? [Completeness, Spec §Clarifications, §Edge Cases]

## Requirement Clarity

- [x] CHK006 Is "key in force" defined on bars with the fallback to the song key? [Clarity, Spec §Edge Cases]
- [x] CHK007 Is a qualifying lead defined (pitched, role Lead, at least five notes)? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK008 Do the edge-case fallback (no lead left) and FR-004 (fewer than two leads) agree? [Consistency, Spec §FR-004, §Edge Cases]
- [x] CHK009 Do spec, data model and contract list the same twelve ids in the same order? [Consistency, Contract]

## Acceptance Criteria Quality

- [x] CHK010 Does each AC test name the old id's failing value and the v2 id's expected value on a planted input? [Measurability, Spec §SC-001]
- [x] CHK011 Is the identity criterion measurable (0 changed old values against the base recording)? [Measurability, Spec §SC-002, §FR-007]

## Scope and Dependencies

- [x] CHK012 Is it explicit that CHART, lock statistics, composite weights and chart2/lock keep reading the old ids? [Scope, Spec §FR-006]
- [x] CHK013 Is the research ruling (versioned route, additive AC-5) cited, with the corpus identity run assigned to research/integration? [Traceability, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
