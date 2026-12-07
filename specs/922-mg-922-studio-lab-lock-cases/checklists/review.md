# Requirements Review Checklist: `studio lab lock-cases` and `studio auto log --trace` (MG-922)

**Purpose**: Reviewer check of requirement quality (equivalence with e06/e60 make_cases and e29, CLI contract,
refusals, no-peek inputs, real-shaped inputs, determinism) before tasks and implementation
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.

## Requirement Completeness

- [ ] CHK001 Are all Python functions being replaced (e06/e60 make_cases; e29 summary, best_trace, share, auc, first_full, stop_index, plan_level, census values, failed_constraint_cases label) named? [Completeness, Spec §Input, FR-005, FR-006]
- [ ] CHK002 Is every output field listed with its rule for both commands? [Completeness, Spec §FR-001..FR-006, data-model.md]
- [ ] CHK003 Is the random generator's required compatibility (which CPython calls, which seeding) stated? [Completeness, Spec §FR-001]
- [ ] CHK004 Is cases_sha256 defined precisely enough to recompute? [Completeness, Spec §FR-002, Clarifications]
- [ ] CHK005 Is catalog registration specified for both hosts with envelope, exit codes, schemas, side effect, examples? [Completeness, Spec §FR-003, FR-004]
- [ ] CHK006 Are the generated documents and the generator-only rule stated? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK007 Is "best so far" defined by the objective order (not the share), including ties? [Clarity, Spec §FR-005, Edge Cases]
- [ ] CHK008 Is stop rule D stated with its numbers? [Clarity, Spec §Clarifications, FR-005]
- [ ] CHK009 Is "a constant curve is reported as e29 reports it" turned into concrete expected values? [Clarity, Spec §US2-2, SC-003]
- [ ] CHK010 Is "by_construction" defined for both labels? [Clarity, Spec §Clarifications, FR-005, FR-006]
- [ ] CHK011 Is the scope cut against the inventory sketch (per-song lock geometry) explicit and justified? [Clarity, Spec §Clarifications, Assumptions]

## Requirement Consistency

- [ ] CHK012 Do refusal codes agree between User Story 3 and the contract? [Consistency, Spec §US3, contract]
- [ ] CHK013 Are test names identical in spec, plan and round plan? [Consistency, Spec §SC-005]
- [ ] CHK014 Is the default budget (12) consistent across spec, data model and contract? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK015 Is case-set equivalence measurable against named files? [Measurability, Spec §SC-001]
- [ ] CHK016 Is trace equivalence measurable as per-value identity on a named run set? [Measurability, Spec §SC-002]
- [ ] CHK017 Does every user story have Given/When/Then scenarios? [Acceptance Criteria, Spec §US1-3]

## Scenario and Edge Case Coverage

- [ ] CHK018 Are no evaluation, fewer evaluations than the budget, a better share with a worse objective, ties and a null note share covered? [Coverage, Spec §Edge Cases]
- [ ] CHK019 Is the unchanged `auto log` output without `--trace` required? [Coverage, Spec §US2-4, FR-004]
- [ ] CHK020 Are all option refusals covered with codes? [Coverage, Spec §US3]

## Non-Functional, No-Peek and Real-Shaped Inputs

- [ ] CHK021 Are inputs restricted to development inputs, excluding R6-004 songs and briefs, registered inputs and the holdout? [Coverage, Spec §FR-010]
- [ ] CHK022 Is condition 9 applied to every `auto log` field the trace reads? [Coverage, Spec §FR-012]
- [ ] CHK023 Are canonical output, offline and read-only rules stated? [Non-Functional, Spec §FR-008]
- [ ] CHK024 Is the Qt-free core placement stated? [Constraint, Spec §FR-009]

## Dependencies and Assumptions

- [ ] CHK025 Is predecessor MG-752 stated? [Dependency, Spec §Assumptions]
- [ ] CHK026 Are e06, e60 and e29 kept unchanged in this feature? [Dependency, Spec §FR-013]
- [ ] CHK027 Is the determinism of offline runs for the oracle stated as an assumption? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
