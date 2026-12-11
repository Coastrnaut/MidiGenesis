# Review Checklist: RP-201 B1 closure requirements quality

**Purpose**: Unit tests for the requirements of the B1 closure (ST independence, exactness, literal verdict, closure
rules, timestamps before pricing, non-writer review)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met. Evaluated by the feature agent at the
research lead's request (CLAUDE.md: checklists reviewed before analyze); evaluation and fixes in Notes.

## Requirement Completeness

- [x] CHK001 Are all five steer §8 items listed with an evidence and closure rule each? [Completeness, Spec §FR-004, FR-006, FR-010..012]
- [x] CHK002 Is the expected value of item 3 (same-ceiling mock) stated, including what "complete" means? [Completeness, Spec §FR-010]
- [x] CHK003 Is the expected value of item 4 (decision-table hash) stated with its byte range and timing? [Completeness, Spec §FR-011]
- [x] CHK004 Is item 5's receipt and its time condition stated? [Completeness, Spec §FR-012, Clarifications]
- [x] CHK005 Are all quantities the ST output must carry per scenario listed? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK006 Is "independent" defined for the ST code (no import or copy of b103, b98, b113 code; data read allowed)? [Clarity, Spec §FR-001]
- [x] CHK007 Is "exact" quantified by an integration error bound? [Clarity, Spec §FR-002]
- [x] CHK008 Is the G1 row class defined (exact cap shares both <= 0.10) and mismatches with b103 handled? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK009 Is "before pricing" defined as a commit-timestamp comparison with the F0b-4 price receipt? [Clarity, Spec §Terms, FR-006]

## Requirement Consistency

- [x] CHK010 Is the verdict rule for the 0.005 literal (120/120) consistent between FR-003, SC-003 and the clarification? [Consistency]
- [x] CHK011 Are the non-writer conditions consistent between Terms, FR-005 and the ledger acceptance (non-writers of MG-1079 003 and MG-1152)? [Consistency]
- [x] CHK012 Is the G1 per-arm condition ("in each arm") consistent between FR-006 and the edge case? [Consistency]

## Acceptance Criteria Quality

- [x] CHK013 Can SC-001..SC-003 be checked from labelled output lines without judgement? [Measurability, Spec §SC-001..003]
- [x] CHK014 Is the end state of SC-004 defined for items that cannot close (OPEN with missing piece)? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK015 Is a lemma violation on an exact row distinguished (FAIL) from a literal miss (OPEN)? [Coverage, Spec §Edge Cases]
- [x] CHK016 Are late denominator/domain commits, two G1 receipts, H1 changes and a regenerated b103 file covered? [Coverage, Spec §Edge Cases]
- [x] CHK017 Is the route for a design-text finding (handoff to RP-190, no design edit) specified? [Coverage, Spec §FR-008]

## Non-Functional and Constraints

- [x] CHK018 Are outcome-blind inputs, holdout pruning and no spend stated? [Constraint, Spec §FR-009]
- [x] CHK019 Is the no-product-change boundary and the engineering handoff stated? [Constraint, Spec §FR-007]
- [x] CHK020 Is the run form of the script (`python -I`, standard library) stated? [Constraint, Spec §FR-001]

## Dependencies and Assumptions

- [x] CHK021 Are predecessors (RP-190, RP-191, MG-1152, MG-1147) tied to the items they unblock? [Dependency, Spec §US2]
- [x] CHK022 Is the assumption that the output rows are the scenarios as run (120 = 2 x 3 x 5 x 4) stated? [Assumption, Spec §Assumptions]

## Notes

- Evaluation 2026-12-10: first pass found CHK002, CHK003, CHK004 (items 3-5 had no closing rule in FRs) and CHK007
  ("exact" unquantified) unmet; spec fixed (FR-002 error bound, FR-010, FR-011, FR-012); second pass 22/22.
