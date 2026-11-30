# Metric Quality Checklist: MG-260 Harmonic descriptors

**Purpose**: Unit tests for the requirements text of the harmony.ext family.
**Created**: 2026-11-30
**Defaults (autonomous run)**: depth Standard; audience PR reviewer; focus synthetic comparisons + intentional dissonance.

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; not implementation status.

## Requirement Completeness

- [x] CHK001 Are all six descriptors specified with formula, units, normalization, unknown rule and confidence? [Completeness, Spec §FR-001, §FR-004, Data model]
- [x] CHK002 Is the substitution of "harmonic rhythm variance" by change rate justified with the redundancy argument? [Completeness, Spec §FR-002, Research]
- [x] CHK003 Is the format, valid range and failure behaviour of declared tensions specified? [Completeness, Spec §FR-003, Edge Cases]

## Requirement Clarity

- [x] CHK004 Are cadence categories defined by scale degrees relative to the key, including minor-key deceptive (VI)? [Clarity, Research]
- [x] CHK005 Is "accented" defined for any meter? [Clarity, Spec §Clarifications]
- [x] CHK006 Is chord merging (equal root and pitch-class set) defined before progression descriptors? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK007 Is it consistent that tension settings affect note-based descriptors but never the baseline? [Consistency, Spec §FR-003, §FR-007]
- [x] CHK008 Do unknown conditions in US3 match the data model table? [Consistency, Spec §US3, Data model]

## Acceptance Criteria Quality

- [x] CHK009 Are synthetic comparison values stated with hand arithmetic and tolerance? [Measurability, Spec §US1, §US2, §SC-001]
- [x] CHK010 Is the expected direction of change under declared tensions measurable? [Measurability, Spec §SC-002]

## Scenario & Edge Case Coverage

- [x] CHK011 Are drums-over-chords and notes-without-chords outcomes defined separately? [Coverage, Spec §US3]
- [x] CHK012 Is the behaviour for a final accented non-chord tone and partial note-chord overlap defined? [Edge Case, Spec §Edge Cases]
- [x] CHK013 Are phrase ends that fall inside a single long chord addressed? [Edge Case, Spec §Clarifications]

## Non-Functional, Dependencies & Assumptions

- [x] CHK014 Is the notes x chords cost bound stated for the reference song? [Non-Functional, Plan §Performance]
- [x] CHK015 Is the statement that dissonance may be intentional and that values are not taste present? [Assumption, Spec §Assumptions]
- [x] CHK016 Is baseline preservation a testable requirement? [Traceability, Spec §FR-007, §SC-004]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead reviewer pass 2026-11-30 (autonomous, owner instruction "use best judgement"): items reviewed against spec.md, docs/metrics/round2-families.md (non-redundancy rationale per metric), docs/metrics/baseline-audit.md, the frozen fixture tests/fixtures/metrics/baseline_v1.txt and its guards, and the independent oracle (oracle.metric_families, 126/126 values agree). Target ranges remain advisory until MG-273 calibration.
