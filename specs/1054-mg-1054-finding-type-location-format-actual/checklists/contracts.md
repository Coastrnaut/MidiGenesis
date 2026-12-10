# Contract Quality Checklist: Finding type, location format and actual-event checks

**Purpose**: Unit tests for the MG-1054 requirements (finding record, location format, key verdict folds, realised
tempo/metre, register/role, form, chromaticism, parity of existing outputs)
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

**Review Ownership**: This checklist is a reviewer-owned requirements-quality review artifact. Mark an item `[x]` only when the reviewer determines the requirements-quality criterion is satisfied.
**Marker Semantics**: `[x]` means the criterion has been reviewed and satisfied for requirements quality. It does not mean implementation work is complete.

Depth: standard. Audience: reviewer before implement. Focus: contract clarity, fold fidelity and parity.

## Requirement Completeness

- [x] CHK001 Are all fields of the finding record and their allowed values listed? [Completeness, Spec §FR-001]
- [x] CHK002 Is every finding code that the checks can emit named in the requirements? [Completeness, Spec §FR-005..FR-011, Gap]
- [x] CHK003 Is the location of a song-wide finding (key, metre at song level) specified, including its tick span? [Completeness, Spec §FR-002, Gap]
- [x] CHK004 Are the new brief fields and their refusal codes fully specified? [Completeness, Spec §FR-008, §FR-011, §FR-013]
- [x] CHK005 Is a requirement stated for a required song role that has no track at all? [Completeness, Gap]
- [x] CHK006 Are the instrument key field's new fields and their values specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK007 Is the third-degree share defined precisely (which degrees, which weights, which denominator)? [Clarity, Spec §FR-005]
- [x] CHK008 Is the modal-target rule unambiguous about needing both tonic and pitch-class set? [Clarity, Spec §FR-005]
- [x] CHK009 Is "passing note" defined with measurable criteria? [Clarity, Spec §FR-011]
- [x] CHK010 Are "truncated" and "extra bars" defined with exact bar/tick thresholds? [Clarity, Spec §FR-009]
- [x] CHK011 Is the tempo tolerance stated as a number? [Clarity, Spec §FR-007]
- [x] CHK012 Is the one-line location text format given exactly? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK013 Do the key rules in FR-005 and the instrument rules in FR-006 agree (same statuses, same modal rule)? [Consistency, Spec §FR-005, §FR-006]
- [x] CHK014 Are severity rules consistent: explicit brief items hard, defaults advisory, out-of-key never hard? [Consistency, Spec §FR-008, §FR-011]
- [x] CHK015 Do the clarifications (100-finding cap, pitched-track rule) appear in the functional requirements they change? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK016 Does each acceptance id (R8F13-AC01..AC06, R8F21-AC06) map to a named story scenario and a named test? [Traceability, Spec §SC-001]
- [x] CHK017 Are the key fixture expectations taken from the cited research tables with exact values? [Measurability, Spec §SC-002]
- [x] CHK018 Is the evidence (test name and log) named for each success criterion? [Measurability, Gap]

## Scenario and Edge Coverage

- [x] CHK019 Are empty-song, unstated-field and default-tempo cases specified? [Coverage, Spec §Edge Cases]
- [x] CHK020 Is behaviour specified for songs with several tempo or metre changes and for non-480 PPQ? [Coverage, Spec §Edge Cases]
- [x] CHK021 Are negative cases for each acceptance id specified (metadata-only pass refused, advisory style, intro silence, hard bounds kept)? [Coverage, Spec §US1-US5]

## Non-Functional, Dependencies and Parity

- [x] CHK022 Are determinism and byte identity of the findings document specified? [Non-Functional, Spec §FR-003, §SC-003]
- [x] CHK023 Is the parity guarantee for existing adherence output and the lab attribute ports stated with its one exception? [Consistency, Spec §FR-014, §Clarifications]
- [x] CHK024 Are offline/no-provider and Qt-free constraints stated? [Non-Functional, Spec §FR-012]
- [x] CHK025 Are predecessors and the implement wait (MG-1032, MG-1037) documented? [Dependency, Spec §Input]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
