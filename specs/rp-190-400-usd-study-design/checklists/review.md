# Review Checklist: RP-190 lock-readiness record

**Purpose**: Requirements-quality review of spec.md and plan.md for the RP-190 lock-readiness record
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the record is done.

## Requirement Completeness

- [x] CHK001 - Does the spec give every one of the seven ledger acceptance items its own requirement? [Completeness, Spec §FR-001..FR-009]
- [x] CHK002 - Is the full set of disposition ids (b140 F1-F20, b141 1-5) enumerated with a count target? [Completeness, Spec §SC-001]
- [x] CHK003 - Are all money values to be recomputed named (rho, W, U, n_G, D, E_avail, pilot bound, idle remainder, g_max) with their N = 3 and N = 4 scope? [Completeness, Spec §FR-002]
- [x] CHK004 - Are the steer §8 values listed exactly, including the two rule values (no automatic second pilot, at-cap estimand)? [Completeness, Spec §FR-003]
- [x] CHK005 - Are the 6 findings-backlog entries identified by id with their source section and commit? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [x] CHK006 - Is "verbatim" for L2/L3/L6 defined (character comparison, which wrapper text is allowed)? [Clarity, Spec §FR-004, §SC-004]
- [x] CHK007 - Is "dry hash" distinguished from H1 with a required label? [Clarity, Spec §FR-006]
- [x] CHK008 - Are the verdict values (MET, NOT MET, BLOCKED) defined with when each applies? [Clarity, Spec §FR-009]
- [x] CHK009 - Is "placed" defined (design section or not-applicable reason, holding row, commit)? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK010 - Is the v6.5 (ledger) vs v6.6 (current) naming reconciled in one stated rule? [Consistency, Spec §Assumptions, §Edge Cases]
- [x] CHK011 - Do the no-edit rules (SC-007) and the findings-backlog append (FR-005) agree? [Consistency, Spec §SC-007]
- [x] CHK012 - Is W's handling (formula checked, value BLOCKED) consistent between FR-002, the clarification and research.md R3? [Consistency]

## Acceptance Criteria Quality

- [x] CHK013 - Is each success criterion countable (numbers or zero targets)? [Measurability, Spec §SC-001..SC-007]
- [x] CHK014 - Can a third party re-run every check from the quickstart without this agent's context? [Measurability, quickstart.md]

## Scenario and Edge Case Coverage

- [x] CHK015 - Does the spec say what happens when a check finds a defect in v6.6 (design note, NOT MET, no edit)? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Does the spec say how a legacy-design finding is handled (not applicable with reason)? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is the case of an ambiguous byte rule covered (state both readings and their hashes)? [Edge Case, Spec §Edge Cases]

## Independence, Scope and Safety

- [x] CHK018 - Does the spec require the arithmetic to be written from formulas, not copied numbers? [Independence, plan.md R2 / research.md R2]
- [x] CHK019 - Does the spec forbid research from filling the ST column and from claiming ST or RP-196 PASS? [Independence, Spec §FR-008]
- [x] CHK020 - Are out-of-scope items (H1 hash, registration, pricing, sends) stated? [Scope, Spec §Input]
- [x] CHK021 - Are outcome-blind, holdout-prune, no-money, no-provider and no-attribution constraints stated? [Safety, Spec §Input]

## Dependencies and Assumptions

- [x] CHK022 - Are external blockers named with their actor (ST non-writer, RP-196, MG-1127 for W)? [Dependency, Spec §FR-008, Clarifications]
- [x] CHK023 - Is the commit model stated (this agent does not commit; the lead's commit is the placement commit)? [Assumption, Spec §Assumptions]

## Notes

- Evaluated by the feature agent after generation (autonomous run, owner rule "review checklists before implement").
- Fixes made before ticking: CHK006 (SC-004 now defines the verbatim comparison: contiguous string after joining wrapped
  lines, table pipes and bold markers removed); CHK008 (FR-009 added: MET, NOT MET, BLOCKED defined). All 23 items
  then met: 23/23 ticked.
