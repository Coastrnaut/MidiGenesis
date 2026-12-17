# Extras Requirements Checklist: MG-3671

**Purpose**: Unit tests for the requirements of the unisons, answers and bend reset checks
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

- [x] CHK001 - Are the written-grid rules (no swing, no late, no looseness) and their off-by-default scope stated? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the unison selection order (two per section, earliest, bass before synth bass) unambiguous? [Clarity, Spec §FR-002]
- [x] CHK003 - Is the match threshold quantified (15 ms)? [Measurability, Spec §FR-002]
- [x] CHK004 - Is the nearest-tick fallback and how it is reported stated? [Edge Case, Spec §FR-002]
- [x] CHK005 - Is the answer word list exact, including the "ans" word-end rule and the drum exclusion? [Clarity, Spec §FR-003]
- [x] CHK006 - Are the three bend classes defined with tick thresholds? [Clarity, Spec §FR-004, US1]
- [x] CHK007 - Is it stated that the bend guard reads the delivered bytes and holds? [Consistency, Spec §FR-004, FR-005]
- [x] CHK008 - Is the record location and its MIDI hash stated? [Completeness, Spec §FR-005]
- [x] CHK009 - Is "delivered bytes unchanged" measurable? [Measurability, Spec §SC-003]
- [x] CHK010 - Are unbuildable charts and missing lanes covered? [Edge Case, Spec §Edge Cases, Clarifications]
- [x] CHK011 - Are offline, Qt-free and no-Python constraints stated? [Non-functional, Spec §FR-006]

## Notes

- Reviewed 2026-12-17; all met.
