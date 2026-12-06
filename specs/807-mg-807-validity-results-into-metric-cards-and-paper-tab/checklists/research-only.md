# Research-only Requirements Quality Checklist: Validity results into metric cards and paper tables (MG-807)

**Purpose**: Unit tests for the requirements of an evidence fold (no product code): traceability to result files,
no selection, no fabricated verdicts, offline, ownership of paper wording.
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the criterion met in spec.md, plan.md or contracts/. Reviewed by the group agent on
2026-12-06 (autonomous run).

## Traceability and evidence

- [x] CHK001 Is the only allowed source of a card verdict named (result files read through the results registry, with the hash condition)? [Completeness, Spec §FR-001]
- [x] CHK002 Is the citation chain from card to registry fully specified, link by link? [Clarity, Spec §FR-007, Plan §Design 5]
- [x] CHK003 Is the state of a field without a result defined (`untested`), including for refused entries? [Completeness, Spec §FR-004, Edge Cases]
- [x] CHK004 Is the mapping from each entry's result to card fields specified with its verdict words? [Clarity, Spec §FR-003]
- [x] CHK005 Are non-verdict E41 pair states (unchecked, outside, inapplicable) excluded from verdicts explicitly? [Edge Case, Spec §FR-003, Edge Cases]

## No selection, no fabrication

- [x] CHK006 Are null, contrary and not-estimable results required to appear with the same prominence as support? [Consistency, Spec §FR-006, Clarifications]
- [x] CHK007 Is it stated that a not-estimable result can never yield `supported`? [Clarity, Spec §FR-006, US3]
- [x] CHK008 Is the pre-MG-769 committed state defined (no results, all `untested`, `not run`) so no development run is presented as of record? [Assumption, Spec §Implementation hold, §Assumptions]
- [x] CHK009 Is hand editing of cards ruled out and made detectable? [Completeness, Clarifications Q1, Spec §FR-007]

## Ownership and boundaries

- [x] CHK010 Is the boundary with docs/lab/paper/ (numbers only, wording through research) stated? [Consistency, Spec §FR-008]
- [x] CHK011 Is "the paper's metric tables" defined (summary page and cards index)? [Clarity, Spec §Assumptions]
- [x] CHK012 Is the offline, 0 USD, no-provider rule stated, including recorded LLM data? [Non-Functional, Spec §FR-009, Clarifications Q4]
- [x] CHK013 Is the interaction with the existing card freshness check (MG-733) stated? [Dependency, Spec §FR-010]

## Acceptance quality

- [x] CHK014 Are summary counts and card counts defined over the same named categories? [Measurability, Spec §FR-005, §SC-003]
- [x] CHK015 Are the planted breaks the check must report enumerated? [Measurability, Spec §SC-004]
- [x] CHK016 Is the acceptance command given with exact test names and count? [Measurability, Spec §SC-005]

## Dependencies

- [x] CHK017 Are the predecessors and the E43 hold (MG-800 contract not on main) documented with what waits? [Dependency, Spec §Implementation hold]
- [x] CHK018 Is the placement decision (evidence.py command instead of a new file) recorded as reversible with its reason? [Assumption, Clarifications Q5, Research R1]
- [x] CHK019 Is the E44 effective number's place (summary only) and its `not run` case defined? [Edge Case, Spec US2/AC3, Research R4]
- [x] CHK020 Are exit codes and verdict reporting consistent with the R6-061 classes? [Consistency, Contract, Plan §Constraints]

## Notes

- Review fix: CHK013 was unmet (the MG-733 freshness check was only in the plan); the spec gained FR-010.
