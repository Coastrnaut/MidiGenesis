# Requirements review checklist: workspace isolation, resume, replay receipts and testability (MG-1764)

**Purpose**: Unit tests for the requirements of this feature (spec, plan, contract) before tasks
**Created**: 2026-12-19

`[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement completeness

- [x] CHK001 - Is the folder each cell receives (workspace and cache) named, and is it stated that no other run path is given to the operation? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the handling of a leftover folder from a killed attempt specified, including the failure code when it cannot be removed? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the moment of removal of a cell's folder (before the next cell starts) specified? [Completeness, Spec §FR-004]
- [x] CHK004 - Are replayed cells given the same fresh workspace rule as recorded runs? [Consistency, Spec §FR-005]

## Requirement clarity

- [x] CHK005 - Is the listing hash defined precisely enough to recompute (line format, path form and separators, order, line ending)? [Clarity, Spec §FR-003]
- [x] CHK006 - Are the two receipt refusal texts and the counter they increase named exactly? [Clarity, Spec §FR-005]
- [x] CHK007 - Is it stated why a matching attempt id also guarantees the same arm? [Clarity, Spec §FR-006]

## Scenario and edge-case coverage

- [x] CHK008 - Are dry-run cells, unreadable receipts and runs recorded before this feature addressed? [Coverage, Spec §Edge Cases]
- [x] CHK009 - Is the right-cell-wrong-sequence receipt case covered? [Edge Case, Spec §Edge Cases]
- [x] CHK010 - Is the exit status of a replay with refused receipts stated? [Exception Flow, Spec §FR-005]

## Acceptance criteria and non-functional

- [x] CHK011 - Are the success criteria countable on planted runs (3 of 3 cells, 1 of 1 refusals, 1 of 1 resumed cell)? [Measurability, Spec §SC-001..003]
- [x] CHK012 - Is "no provider, no real sends, no rerun of recorded studies" stated as a requirement? [Non-Functional, Spec §FR-007]
- [x] CHK013 - Is the limit of the isolation guarantee (in-process operations, proven by a planted operation) recorded as an assumption rather than hidden? [Assumption, research.md]

## Notes

- Reviewed 2026-12-19 against spec, plan, research, data model and contract; CHK005 needed the path separator rule, added to FR-003.
- `/speckit-implement` reads this state; it does not change the markers.
