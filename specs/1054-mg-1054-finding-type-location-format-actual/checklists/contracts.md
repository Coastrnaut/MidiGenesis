# Contract Quality Checklist: Finding type, location format and actual-event checks

**Purpose**: Unit tests for the MG-1054 requirements (finding record, location format, key verdict folds, realised
tempo/metre, register/role, form, chromaticism, parity of existing outputs)
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

**Review Ownership**: This checklist is a reviewer-owned requirements-quality review artifact. Mark an item `[x]` only when the reviewer determines the requirements-quality criterion is satisfied.
**Marker Semantics**: `[x]` means the criterion has been reviewed and satisfied for requirements quality. It does not mean implementation work is complete.

Depth: standard. Audience: reviewer before implement. Focus: contract clarity, fold fidelity and parity.

## Requirement Completeness

- [ ] CHK001 Are all fields of the finding record and their allowed values listed? [Completeness, Spec §FR-001]
- [ ] CHK002 Is every finding code that the checks can emit named in the requirements? [Completeness, Spec §FR-005..FR-011, Gap]
- [ ] CHK003 Is the location of a song-wide finding (key, metre at song level) specified, including its tick span? [Completeness, Spec §FR-002, Gap]
- [ ] CHK004 Are the new brief fields and their refusal codes fully specified? [Completeness, Spec §FR-008, §FR-011, §FR-013]
- [ ] CHK005 Is a requirement stated for a required song role that has no track at all? [Completeness, Gap]
- [ ] CHK006 Are the instrument key field's new fields and their values specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK007 Is the third-degree share defined precisely (which degrees, which weights, which denominator)? [Clarity, Spec §FR-005]
- [ ] CHK008 Is the modal-target rule unambiguous about needing both tonic and pitch-class set? [Clarity, Spec §FR-005]
- [ ] CHK009 Is "passing note" defined with measurable criteria? [Clarity, Spec §FR-011]
- [ ] CHK010 Are "truncated" and "extra bars" defined with exact bar/tick thresholds? [Clarity, Spec §FR-009]
- [ ] CHK011 Is the tempo tolerance stated as a number? [Clarity, Spec §FR-007]
- [ ] CHK012 Is the one-line location text format given exactly? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK013 Do the key rules in FR-005 and the instrument rules in FR-006 agree (same statuses, same modal rule)? [Consistency, Spec §FR-005, §FR-006]
- [ ] CHK014 Are severity rules consistent: explicit brief items hard, defaults advisory, out-of-key never hard? [Consistency, Spec §FR-008, §FR-011]
- [ ] CHK015 Do the clarifications (100-finding cap, pitched-track rule) appear in the functional requirements they change? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK016 Does each acceptance id (R8F13-AC01..AC06, R8F21-AC06) map to a named story scenario and a named test? [Traceability, Spec §SC-001]
- [ ] CHK017 Are the key fixture expectations taken from the cited research tables with exact values? [Measurability, Spec §SC-002]
- [ ] CHK018 Is the evidence (test name and log) named for each success criterion? [Measurability, Gap]

## Scenario and Edge Coverage

- [ ] CHK019 Are empty-song, unstated-field and default-tempo cases specified? [Coverage, Spec §Edge Cases]
- [ ] CHK020 Is behaviour specified for songs with several tempo or metre changes and for non-480 PPQ? [Coverage, Spec §Edge Cases]
- [ ] CHK021 Are negative cases for each acceptance id specified (metadata-only pass refused, advisory style, intro silence, hard bounds kept)? [Coverage, Spec §US1-US5]

## Non-Functional, Dependencies and Parity

- [ ] CHK022 Are determinism and byte identity of the findings document specified? [Non-Functional, Spec §FR-003, §SC-003]
- [ ] CHK023 Is the parity guarantee for existing adherence output and the lab attribute ports stated with its one exception? [Consistency, Spec §FR-014, §Clarifications]
- [ ] CHK024 Are offline/no-provider and Qt-free constraints stated? [Non-Functional, Spec §FR-012]
- [ ] CHK025 Are predecessors and the implement wait (MG-1032, MG-1037) documented? [Dependency, Spec §Input]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
