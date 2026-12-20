# Requirements review checklist: append-only ledger, refusals, lane-switch integration and testability (MG-2092)

**Purpose**: Unit tests for the requirements of this feature (spec, plan, contract) before tasks
**Created**: 2026-12-19

`[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement completeness

- [x] CHK001 - Are the ledger's file name, location and every field of an event specified? [Completeness, Spec §FR-001, Data model]
- [x] CHK002 - Is the allowed set of statuses and backends listed? [Completeness, Spec §FR-002, §Clarifications]
- [x] CHK003 - Is "append-only" defined as never changing an earlier byte? [Clarity, Spec §FR-001]
- [x] CHK004 - Is the list command and its refusal of a damaged ledger specified? [Completeness, Spec §FR-006]

## Requirement clarity

- [x] CHK005 - Is "damaged" defined (non-object line, wrong schema, no final line ending)? [Clarity, Spec §FR-003]
- [x] CHK006 - Are duplicate and backward-attempt refusals defined with the exact key (cell, attempt, status) and codes? [Clarity, Spec §FR-004]
- [x] CHK007 - Are argument bounds (attempt range, stage and cell lengths, note length and single line) stated? [Edge Case, Spec §Edge Cases, §Clarifications]

## Requirement consistency

- [x] CHK008 - Do exit codes agree between clarifications and contract (0, 2, 3, 5, 7)? [Consistency, Spec §Clarifications, contracts/cli.md]
- [x] CHK009 - Is the edge case on attempt order consistent with FR-004 (no backward attempt)? [Consistency, Spec §Edge Cases]
- [x] CHK010 - Is the lane-switch ordering (ledger checked before any write, attempt 1 only if absent) stated the same in spec and contract? [Consistency, Spec §FR-005]

## Scenario coverage and acceptance

- [x] CHK011 - Are the planted refusals and the planted switch countable outcomes with byte-identity checks? [Measurability, Spec §SC-001..003]
- [x] CHK012 - Is the missing-run-folder case covered? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is it stated that `mg_evidence run`'s own journal and recorded stages are unchanged? [Scope, Spec §Clarifications, §Assumptions]

## Non-functional

- [x] CHK014 - Are secrets kept out of the ledger by a stated rule? [Security, Spec §Clarifications]
- [x] CHK015 - Is "no network, provider, key or credential" a requirement? [Non-Functional, Spec §FR-007]

## Notes

- Reviewed 2026-12-19; CHK007 and CHK012 needed the attempt upper bound, the stage/cell lengths and the missing-folder case in the spec edge cases (added).
- `/speckit-implement` reads this state; it does not change the markers.
