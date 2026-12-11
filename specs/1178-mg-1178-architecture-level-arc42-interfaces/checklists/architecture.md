# Architecture Checklist: Architecture level (arc42, interfaces)

**Purpose**: Requirements-quality review of the MG-1178 spec and plan before tasks and analysis
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality item met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Is the mapping rule defined for every pilot system requirement, including the meaning of "explicit gap"? [Completeness, Spec §FR-001]
- [x] CHK002 Are all mandatory component fields listed with their allowed values? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK003 Are the interface kinds listed as a closed set? [Completeness, Spec §FR-002]
- [x] CHK004 Is the source, format and refresh process of the recorded interface list specified? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK005 Are the mandatory fields and status words of decision records specified? [Completeness, Spec §FR-006]
- [x] CHK006 Are the metamodel version 4 additions (fields, rules, option) fully listed? [Completeness, Spec §FR-011]

## Requirement Clarity

- [x] CHK007 Is "high risk" defined by named criteria rather than judgement alone? [Clarity, Spec §FR-004]
- [x] CHK008 Are the twelve arc42 section names and their order stated or referenced unambiguously? [Clarity, Spec §FR-005, Story 3]
- [x] CHK009 Is a "stale" interface table defined precisely, and is its effect (notice, not pass) stated? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK010 Are finding names consistent across spec, data model and contract? [Consistency, Spec §FR-001..FR-010]
- [x] CHK011 Is the record vocabulary (`design`, `decision`, `req`, levels, links) consistent with the MG-1171 metamodel? [Consistency, Spec §Key Entities]
- [x] CHK012 Is the "one rule check, no second checker" rule consistent with MG-1171 and MG-1177? [Consistency, Spec §FR-011]

## Acceptance Criteria Quality

- [x] CHK013 Can every success criterion be measured from the rule check's counts? [Measurability, Spec §SC-001..SC-005, FR-007]
- [x] CHK014 Does each planted fixture name the one finding it must produce? [Measurability, Spec §FR-010]

## Scenario and Edge Case Coverage

- [x] CHK015 Are requirements met by several components, constraint-style requirements and closed gaps covered? [Coverage, Spec §Edge Cases]
- [x] CHK016 Is per-wave acceptance defined, including that earlier waves stay valid as new subsystems are added? [Coverage, Spec §FR-008]

## Non-Functional, Dependencies and Boundaries

- [x] CHK017 Is a time bound stated for the rule check over the architecture? [Gap, Plan §Performance Goals]
- [x] CHK018 Is independence from the product, tests, build files, `specs/`, ledgers and holdout paths stated, including that the docs job never builds or runs the product? [Completeness, Spec §FR-009]
- [x] CHK019 Are the parked start, predecessors (MG-1171, MG-1172, MG-1173, MG-1177, MG-1168) and the arc42 licence limit documented? [Dependency, Spec §Assumptions, Edge Cases]

## Notes

- Review items before `/speckit-analyze`; `/speckit-implement` reads but never changes the markers.
