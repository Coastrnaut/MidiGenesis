# Requirements Review Checklist: `studio lab seam-table` (MG-921)

**Purpose**: Reviewer check of requirement quality (equivalence with e17, C14 null, realisation checks, CLI contract,
refusals, no-peek inputs, real-shaped inputs, determinism) before tasks and implementation
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.

## Requirement Completeness

- [ ] CHK001 Are all e17 functions being replaced (realise, boundary_rows, density, bar_of, seed_values) named? [Completeness, Spec §Input]
- [ ] CHK002 Is every record field listed with its rule? [Completeness, Spec §FR-001..FR-006, data-model.md]
- [ ] CHK003 Is the realisation route stated precisely (the snapshot call with seed, engine mode, humanize off, groove 0)? [Completeness, Spec §FR-001]
- [ ] CHK004 Is the C14 null behaviour and its exact reason text specified for both modes? [Completeness, Spec §FR-005]
- [ ] CHK005 Is catalog registration specified for both hosts with envelope, exit codes, schemas, side effect, example? [Completeness, Spec §FR-007]
- [ ] CHK006 Are the generated documents and generator-only rule stated? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK007 Is the density definition unambiguous (which notes, which bars, unit, tolerance)? [Clarity, Spec §FR-002]
- [ ] CHK008 Is "voided as e17 does" defined (identity_same false)? [Clarity, Spec §US1-3, FR-003]
- [ ] CHK009 Is "holds by construction" versus "computed" defined? [Clarity, Spec §FR-003]
- [ ] CHK010 Is "dev plans" a concrete set with seeds? [Clarity, Spec §Assumptions, SC-001]

## Requirement Consistency

- [ ] CHK011 Do refusal codes agree between User Story 2 and the contract? [Consistency, Spec §US2, contract]
- [ ] CHK012 Is sep1 described consistently (Clarifications, Edge Cases, FR-004, FR-012)? [Consistency]
- [ ] CHK013 Are test names identical in spec, plan and round plan? [Consistency, Spec §SC-005]

## Acceptance Criteria Quality

- [ ] CHK014 Is equivalence measurable as per-field identity on a named case set? [Measurability, Spec §SC-001]
- [ ] CHK015 Is the C14 behaviour pinned by a named test? [Measurability, Spec §SC-002]
- [ ] CHK016 Is determinism and snapshot-route identity measurable? [Measurability, Spec §SC-003]
- [ ] CHK017 Does every user story have Given/When/Then scenarios? [Acceptance Criteria, Spec §US1-2]

## Scenario and Edge Case Coverage

- [ ] CHK018 Are single-section plans, null subtypes, non-hit subtypes, density disagreements and empty bars covered? [Coverage, Spec §Edge Cases]
- [ ] CHK019 Are humanised/grooved realisations and a differing default realisation covered? [Coverage, Spec §US1-3]
- [ ] CHK020 Are all option refusals covered with codes? [Coverage, Spec §US2]

## Non-Functional, No-Peek and Real-Shaped Inputs

- [ ] CHK021 Are inputs restricted to development plans, excluding R6-004 plans, registered inputs and the holdout? [Coverage, Spec §FR-011]
- [ ] CHK022 Is condition 9 applied to every studio-output field the record reads? [Coverage, Spec §FR-013]
- [ ] CHK023 Are privacy, canonical output, read-only and offline rules stated? [Non-Functional, Spec §FR-008, FR-009]
- [ ] CHK024 Is the Qt-free core placement and the unchanged seam-contract guard stated? [Constraint, Spec §FR-010]

## Dependencies and Assumptions

- [ ] CHK025 Is predecessor MG-891 stated? [Dependency, Spec §Assumptions]
- [ ] CHK026 Is e17 kept unchanged in this feature? [Dependency, Spec §FR-014]
- [ ] CHK027 Is the absence of a transition-off mode recorded as an assumption? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
