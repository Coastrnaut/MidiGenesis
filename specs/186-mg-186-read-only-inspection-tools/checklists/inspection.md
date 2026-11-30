# Inspection Tools Requirements Checklist: MG-186 Read-only inspection tools

**Purpose**: Requirements-quality review of schema validation, paging, bounded context, read-only invariants, security and evidence
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.
`/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [ ] CHK001 - Are all seven tools named with their capabilities and side-effect class? [Completeness, Spec Clarifications, FR-001]
- [ ] CHK002 - Is the output shape of every tool specified field by field (summary, section, note, chord, motif, engine, metric)? [Completeness, data-model.md]
- [ ] CHK003 - Are page maxima and defaults specified for every list view? [Completeness, Spec FR-005]
- [ ] CHK004 - Are typed error codes listed for every failure mode named in Edge Cases? [Completeness, contracts/inspection.md]

## Requirement Clarity

- [ ] CHK005 - Is "bounded context" quantified (256 KiB compact JSON, 512-byte text fields) with the measurement method? [Clarity, Spec Clarifications]
- [ ] CHK006 - Is the bar-range filter defined precisely (1-based, inclusive, by note start)? [Clarity, Spec FR-006, research D5]
- [ ] CHK007 - Is the end-of-list representation (`next_offset = -1`) unambiguous and of one type? [Clarity, Spec FR-004]
- [ ] CHK008 - Is the engine text match defined (fields searched, case-insensitivity, length bound)? [Clarity, Spec FR-007]

## Requirement Consistency

- [ ] CHK009 - Are identifier formats consistent with the MG-185 workspace contract? [Consistency, Spec FR-002]
- [ ] CHK010 - Is "read-only" consistent with the rule that inspection never opens a project implicitly? [Consistency, Spec FR-003, Clarifications]
- [ ] CHK011 - Do page limits in the contract match the spec (notes 500, others 200)? [Consistency, Spec FR-005]

## Acceptance Criteria Quality

- [ ] CHK012 - Can "agree with the compiled score" be measured with an independent oracle? [Measurability, Spec SC-001]
- [ ] CHK013 - Is the minimum number and variety of schema-negative cases specified? [Measurability, Spec SC-002]
- [ ] CHK014 - Is the size bound required on a large fixture (>= 5 000 notes)? [Measurability, Spec SC-003]

## Scenario & Edge Case Coverage

- [ ] CHK015 - Are offset-beyond-total, empty query and empty bar ranges specified? [Coverage, Spec Edge Cases]
- [ ] CHK016 - Are candidate inspection and candidate/project mismatch addressed? [Coverage, Spec US1, Edge Cases]
- [ ] CHK017 - Is behaviour for a closed session specified? [Coverage, Spec Edge Cases]

## Non-Functional: Security, Offline, Locks

- [ ] CHK018 - Is it required that no result or error contains a file-system path? [Security, Spec FR-008]
- [ ] CHK019 - Is it required that tools have no shell, file, network or process capability and write nothing? [Security, Spec FR-003, Context]
- [ ] CHK020 - Is it required that lock flags are reported but never changed by inspection? [Locks, Spec FR-003, US1]
- [ ] CHK021 - Is the toolservice required to stay Qt-free and offline (core-only build)? [Dependency, Spec FR-009]

## Dependencies, Evidence & Regression

- [ ] CHK022 - Are dependencies on MG-183/MG-185 and the generator/metric registries documented? [Assumption, Spec Assumptions]
- [ ] CHK023 - Is the golden refresh procedure for `tools/list` documented and limited to the new tools? [Regression, plan.md Migration]
- [ ] CHK024 - Are evidence logs (red phase, feature check) and preserved historical gates required? [Evidence, plan.md Gate]
- [ ] CHK025 - Is license/provenance impact (no copied material, MIT preserved) addressed? [Constraint, plan.md Constitution Check]

## Notes

- Generated in an autonomous run; all items left unchecked for the lead reviewer.
