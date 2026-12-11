# Comparator Requirements Quality Checklist: DAW report schema 2 and exact comparator

**Purpose**: Unit tests for the requirements of the schema 2 report and the exact comparator
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is done.

## Requirement Completeness

- [x] CHK001 - Are all note tuple fields (channel, pitch, velocity, start, end, muted) named in the requirements? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all control event kinds and their fields (channel, number, value, position) listed? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the behaviour for an unknown report schema version specified? [Completeness, Spec §FR-006]
- [x] CHK004 - Is the behaviour for a schema 2 report missing its lists specified? [Completeness, Spec §FR-006]
- [x] CHK005 - Are the names of the new checks and the new CTests stated? [Completeness, Spec §FR-003, §FR-009]

## Requirement Clarity

- [x] CHK006 - Is the position tolerance quantified and tied to the report precision and file division? [Clarity, Spec §FR-004]
- [x] CHK007 - Is the unit of comparison (project quarter notes vs take PPQ) stated unambiguously? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK008 - Is the difference line format specified precisely enough to assert in a test? [Clarity, Spec §FR-005, contracts/report-schema-2.md]
- [x] CHK009 - Is "independent SMF reader" identified so it cannot be confused with the product reader? [Clarity, Spec §FR-003]
- [x] CHK010 - Is the decoding of raw host control data (bend centre, pressure, poly key) defined? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK011 - Do the difference-line wording in FR-005 and the contract agree? [Consistency, Spec §FR-005]
- [x] CHK012 - Do FR-010 ("count and range unchanged") and the duplicate-note negative agree with each other? [Consistency, Spec §FR-010, US1-4]
- [x] CHK013 - Are the track-matching rules for the exact checks consistent with the existing track checks? [Consistency, Clarifications]
- [x] CHK014 - Is the unchanged run-root version gate consistent with the archived evidence still passing? [Consistency, Spec §FR-013]

## Acceptance Criteria Quality

- [x] CHK015 - Is each success criterion measurable with a count or a byte comparison? [Measurability, Spec §SC-001..SC-004]
- [x] CHK016 - Does every planted negative name the check expected to catch it? [Acceptance Criteria, data-model.md]

## Scenario and Edge Case Coverage

- [x] CHK017 - Are repeated identical notes covered by a requirement and a negative case? [Coverage, Spec §US1-4, §FR-001]
- [x] CHK018 - Are muted host notes and velocity-zero note-on addressed? [Edge Case, Spec Edge Cases]
- [x] CHK019 - Is an off-grid host position (not on a file tick) addressed? [Edge Case, Spec §FR-004]
- [x] CHK020 - Is the case of a very fine division where the tolerance would exceed half a tick addressed? [Edge Case, Spec §FR-004]
- [x] CHK021 - Is the odd meter plus tempo change map (AC03) covered with a negative? [Coverage, Spec §US3]

## Non-Functional, Safety and Claims

- [x] CHK022 - Is schema 1 byte identity stated with an evidence path independent of local-only evidence? [Non-Functional, Spec §FR-007, §US4]
- [x] CHK023 - Do requirements forbid any host pass claim and keep host parts "not run"? [Claims, Spec §FR-011]
- [x] CHK024 - Are offline, no-provider and no-evidence-write constraints stated? [Privacy, Spec §FR-012]
- [x] CHK025 - Is the run time bound of the native tests stated? [Non-Functional, Spec §SC-004]

## Dependencies and Assumptions

- [x] CHK026 - Is the fact that the host script change is not executed in this feature stated as an assumption with its follow-up owner? [Assumption, Spec Assumptions]
- [x] CHK027 - Are the shared-file write orders (S1, S10) and predecessors named? [Dependency, Spec Input]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.

## Review (2026-12-10, before analyze)

All 27 items evaluated against spec, plan, data model and contract. Fixed before ticking:
- CHK011: FR-005 wording differed from the contract; FR-005 now uses the contract's line forms and links it.
- CHK012: FR-010 and US1-4 said a dropped duplicate (count changes) while FR-010 required an unchanged count; both now
  say the second copy is replaced by a copy of another note (count unchanged), as in data-model.md.
- CHK019: the off-grid host position was not in the edge cases; added.
- FR-013 moved after FR-012 (numbering order).
Result: 27/27 ticked.
