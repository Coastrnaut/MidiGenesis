# Review Checklist: RP-202 money-safety proof requirements quality

**Purpose**: Unit tests for the requirements of the B2 ST proof and fixture review (premises, transition coverage, ten
classes, integer money, non-writer RT, zero sends)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met. Evaluated by the feature agent at the
research lead's request (CLAUDE.md: checklists reviewed before analyze); evaluation and fixes in Notes.

## Requirement Completeness

- [x] CHK001 Are all five transitions (reserve, dispatch, settle, hold, release) required to be covered per pot and globally? [Completeness, Spec §FR-002]
- [x] CHK002 Are all ten steer §9 fixture classes named and required to map to a lemma or premise? [Completeness, Spec §FR-004]
- [x] CHK003 Is the §25 requirement that EL re-runs each lemma against a named fixture captured? [Completeness, Spec §FR-012]
- [x] CHK004 Is the scope of the 400,000,000 cap (usage before tax; non-usage charges outside) stated? [Completeness, Spec §FR-013]
- [x] CHK005 Is every §21 item 3 fixture required to be mapped (none dropped)? [Completeness, Spec §FR-006, Clarifications]

## Requirement Clarity

- [x] CHK006 Is the rounding direction for reservations, kappa products and returns specified? [Clarity, Spec §FR-002]
- [x] CHK007 Is "ST proof" defined with its parts (premises, claim, argument, cite, fixture)? [Clarity, Spec §Terms, FR-001]
- [x] CHK008 Is the containment level (block) and the place of NE6' pair holds stated? [Clarity, Spec §FR-011, Clarifications]
- [x] CHK009 Is "premise not stated in v6.5" given a required marking and a route? [Clarity, Spec §FR-003, Clarifications]

## Requirement Consistency

- [x] CHK010 Are steer §9's "sum <= 400,000,000" and v6.5's "operating pots <= 400,000,000 - X" reconciled? [Consistency, Spec §FR-005, Clarifications]
- [x] CHK011 Are the non-writer rules consistent across Terms, FR-007, FR-008 and the ledger acceptance (non-writers of MG-1079 003 and MG-1152)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK012 Can SC-001..SC-003 be counted from the documents without judgement? [Measurability, Spec §SC-001..003]
- [x] CHK013 Is "0 sends" a countable field of each fixture row? [Measurability, Spec §FR-006, FR-007]
- [x] CHK014 Is the end state for unclosable rows defined (OPEN with missing piece)? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK015 Are held-forever requests, mid-block halts and the cell-stop counting of held requests covered? [Coverage, Spec §Edge Cases]
- [x] CHK016 Are price change, overflow, contention, 429 and a single X draw covered? [Coverage, Spec §Edge Cases]

## Non-Functional and Constraints

- [x] CHK017 Are outcome-blind inputs, holdout pruning, no money and no provider stated? [Constraint, Spec §FR-010]
- [x] CHK018 Is the no-product/no-design-edit boundary with handoff routes stated? [Constraint, Spec §FR-009]

## Dependencies and Assumptions

- [x] CHK019 Are engineering predecessors (MG-1079 FR-002/003, MG-1127, MG-1150/1151) tied to what they supply? [Dependency, Spec §Input, US2]
- [x] CHK020 Is the dependence on design v6.5 (pre-lock) and N = 3 stated? [Assumption, Spec §Assumptions]

## Notes

- Evaluation 2026-12-10: first pass found CHK003 (EL re-run per lemma from §25 missing) and CHK004 (cap scope) unmet;
  spec fixed (FR-012, FR-013); second pass 20/20.
