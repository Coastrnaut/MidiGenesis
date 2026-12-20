# Versioned Metric Requirements Checklist (MG-2063)

**Purpose**: Unit tests for the requirements of the twelve new ids and the old-id freeze
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Is each `_v2` id's difference from its old id stated in one sentence a reader can test? [Completeness, Spec §FR-001..FR-004]
- [ ] CHK002 Is the scale used by the weighted chromaticism (which key, which notes) stated? [Gap, Spec §FR-005]
- [ ] CHK003 Are unknown rules stated for every new id, including the all-unknown lead case? [Completeness, Spec §FR-001..FR-005, §Clarifications]
- [ ] CHK004 Is the confidence of the aggregated melody ids defined? [Completeness, Spec §Clarifications]
- [ ] CHK005 Are the "held note" and "chordal part" cases of the voice pairing defined? [Completeness, Spec §Clarifications, §Edge Cases]

## Requirement Clarity

- [ ] CHK006 Is "key in force" defined on bars with the fallback to the song key? [Clarity, Spec §Edge Cases]
- [ ] CHK007 Is a qualifying lead defined (pitched, role Lead, at least five notes)? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK008 Do the edge-case fallback (no lead left) and FR-004 (fewer than two leads) agree? [Consistency, Spec §FR-004, §Edge Cases]
- [ ] CHK009 Do spec, data model and contract list the same twelve ids in the same order? [Consistency, Contract]

## Acceptance Criteria Quality

- [ ] CHK010 Does each AC test name the old id's failing value and the v2 id's expected value on a planted input? [Measurability, Spec §SC-001]
- [ ] CHK011 Is the identity criterion measurable (0 changed old values against the base recording)? [Measurability, Spec §SC-002, §FR-007]

## Scope and Dependencies

- [ ] CHK012 Is it explicit that CHART, lock statistics, composite weights and chart2/lock keep reading the old ids? [Scope, Spec §FR-006]
- [ ] CHK013 Is the research ruling (versioned route, additive AC-5) cited, with the corpus identity run assigned to research/integration? [Traceability, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
