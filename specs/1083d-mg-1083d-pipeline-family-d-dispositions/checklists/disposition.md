# Disposition Checklist: MG-1083d family D slice D

**Purpose**: requirements-quality review of the slice D dispositions (retire, hand over)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfactory; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are all nine files of the slice named with one disposition each? [Completeness, Spec §Scope]
- [x] CHK002 Is the caller proof's search scope (path and module-name forms) specified? [Completeness, Spec §FR-001]
- [x] CHK003 Are the hit kinds of the caller proof defined, including which kinds block deletion? [Clarity, Spec §Key Entities]
- [x] CHK004 Is the allowance removal scoped to the one path, leaving the other entries of that list? [Completeness, Spec §FR-002]
- [x] CHK005 Is the census reason for the fixture rows required to name the runner that loads them? [Completeness, Spec §FR-003]

## Requirement Consistency

- [x] CHK006 Is the successor id for the fixture analyses the same as MG-1083b's choice for the runner fixtures? [Consistency, Spec §Clarifications]
- [x] CHK007 Do the map, slice table and census requirements agree on the nine removed map rows? [Consistency, Spec §FR-003, §FR-004]
- [x] CHK008 Is "slice D changes no test registration" consistent with the proving tests listed? [Consistency, Spec §Scope, §SC-004]

## Acceptance Criteria Quality

- [x] CHK009 Are the success criteria countable (import 0, command 0; 8 more pending MG-1085 rows; one fewer file)? [Measurability, Spec §SC-001, §SC-003]
- [x] CHK010 Is "fixture bytes unchanged" stated as a verifiable requirement? [Measurability, Spec §FR-003]
- [x] CHK011 Are known failures allowed in SC-004 bounded to the brief's named list? [Clarity, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK012 Is the case of a later file importing the retired helper covered? [Edge Case, Spec §Edge Cases]
- [x] CHK013 Is the allowlist self-check's well-formedness addressed after the removal? [Edge Case, Spec §Edge Cases]
- [x] CHK014 Is reconciliation consumer drift addressed? [Coverage, Spec §FR-005]
- [x] CHK015 Is the fallback stated if MG-1085 does not accept the fixtures? [Assumption, Spec §Assumptions]

## Safety Boundaries

- [x] CHK016 Are registration, deviation, frozen, gated-spec, pinned-doc, live experiment Python and holdout paths excluded explicitly? [Completeness, Spec §FR-006]
- [x] CHK017 Is the treatment of historical mentions (docs, older specs, CMake comments) stated? [Clarity, Spec §Clarifications]

## Notes

- `/speckit-implement` reads these markers; it does not change them.

Review 2026-12-10 (slice agent): 17/17 met. CHK003 needed an edit: FR-001 now states the search forms and that an
import or command hit blocks deletion.
