# Requirements Review Checklist: MG-897 E44 engine-family factor

**Purpose**: Unit-test the spec, plan and contracts for completeness, clarity, consistency and protocol safety before
tasks and implementation.
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/engine-family-cli.md](../contracts/engine-family-cli.md)

## Requirement Completeness

- [x] CHK001 Are all four families defined by a rule, with the rule's source named? [Completeness, Spec FR-001, contract engine-families.md]
- [x] CHK002 Is the behaviour for a pick equal to the declared engine, a short chain and no contrast candidate specified? [Completeness, Spec FR-003, Edge Cases]
- [x] CHK003 Are the parameters a substitute receives specified (declared ones clamped, others dropped, density_mode kept)? [Completeness, Spec FR-004]
- [x] CHK004 Is the failure of a substitute in a section specified, with its diagnostic and count? [Completeness, Spec FR-005]
- [x] CHK005 Are both CLI commands, the option values and the refusal cases specified? [Completeness, Spec FR-006, FR-008, contract]
- [x] CHK006 Is every field of the engine_family result block defined? [Completeness, Spec FR-007, data-model.md]
- [x] CHK007 Are E44's planned rows, clusters and per-family coverage outputs defined? [Completeness, Spec FR-010, data-model.md]
- [x] CHK008 Is the recorded-plan stratum's treatment stated? [Completeness, Spec FR-011]
- [x] CHK009 Are the generated documentation surfaces that must name the option listed? [Completeness, Spec FR-012]

## Requirement Clarity

- [x] CHK010 Is "contrast" stated without reference to any measured or listening property? [Clarity, Spec FR-001, Clarifications]
- [x] CHK011 Is "byte-identical" tied to a pinned pre-feature hash on a named song and seed? [Clarity, Spec SC-001, US1-1]
- [x] CHK012 Is "distinct realisation" defined (piece sha256)? [Clarity, Spec FR-010, US3-2]
- [x] CHK013 Is "authored cell" defined (THEME and PHRASE cells)? [Clarity, Spec FR-007, data-model.md]
- [x] CHK014 Is "development fixtures" made concrete (named folders)? [Clarity, Spec FR-013]

## Requirement Consistency

- [x] CHK015 Do the Clarifications agree with FR-001..FR-013 (no contradiction on contrast, scope, unit or no-peek)? [Consistency]
- [x] CHK016 Do the contract table and the spec agree on contract order (declared, primary, alternate, contrast)? [Consistency, Spec FR-010, contract]
- [x] CHK017 Does the 480 design agree with MG-801's record (amendment 001 replaces mismatch 1; MG-801's spec.md unchanged)? [Consistency, Assumptions]
- [x] CHK018 Is the invariant substituted + kept_declared = engine_cells consistent with FR-003 and the declared family (0 kept for declared)? [Consistency, data-model.md]

## Acceptance Criteria Quality

- [x] CHK019 Does every user story have Given/When/Then scenarios and an independent test? [Acceptance, US1-US3]
- [x] CHK020 Are the success criteria countable (2 of 2, 13 of 13, 480/24/120, 24/6)? [Measurability, SC-001..SC-004]
- [x] CHK021 Are the CTest names that prove the feature named? [Measurability, SC-005]

## Protocol, Privacy and Safety

- [x] CHK022 Is the no-peek rule stated, including that no R6-004 metric matrix or effective number is computed by tests? [Protocol, FR-013]
- [x] CHK023 Is the rule that no family changes after any E44 output stated, with who may change the rules before? [Protocol, Clarifications, Assumptions]
- [x] CHK024 Are offline operation, the Qt-free core and the untouched seam code map stated? [Constraint, FR-014]
- [x] CHK025 Is it stated that nothing is dropped beyond registered technical failures, and that failures are never resent? [Protocol, FR-010, US3-3]
- [x] CHK026 Is it stated that no provider, spend or network is involved? [Constraint, FR-014, plan Constitution Check]

## Dependencies and Assumptions

- [x] CHK027 Are the predecessors (MG-801, MG-722, MG-760, MG-651, MG-652 per the plan entry, MG-636 fallback) and the MG-769 dependency stated? [Dependency, Assumptions, Input]
- [x] CHK028 Is the limitation that a stored family realisation records no family stated, with how to reproduce it? [Assumption, Edge Cases]

## Notes

- Evaluated 2026-12-06 against spec.md (with Clarifications), plan.md, data-model.md and contracts/; 28/28 met. Fix made
  during review: none needed beyond the Assumptions wording on MG-801 (amendment 001), applied in the specify commit.
