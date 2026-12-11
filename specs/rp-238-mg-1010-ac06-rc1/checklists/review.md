# Review Checklist: MG-1010 AC06 RC1 cost-baseline receipt (RP-238)

**Purpose**: Unit tests for the requirements text (outcome-blindness, source and hash rules, exclusions, no pooling, uncertainty handling, review rule)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text meets the item. Evaluated by the research agent at the research
lead's request (autonomous run); fixes made to the spec are marked (fixed).

## Requirement Completeness

- [x] CHK001 Are every figure in a row and its unit and precision listed? [Completeness, Spec §Clarifications, §FR-011, §Key Entities]
- [x] CHK002 Are "billed" and "booked" each defined with their source kind? [Completeness, Spec §Terms]
- [x] CHK003 Are attempts, retries and successes defined so the per-attempt and per-success figures of R8F06-AC06 are computable? [Gap, Spec §Terms] (fixed: retry defined)
- [x] CHK004 Is the row list tied to one source (RP-192) with its order? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK005 Are "P-line value" and "optimised-build value" defined by line names and build id rather than by figure? [Clarity, Spec §Terms, §FR-004]
- [x] CHK006 Is "never pooled" defined to forbid totals, means and medians across entries? [Clarity, Spec §Terms, §FR-005]
- [x] CHK007 Is "non-writer" defined and is the review output specified? [Clarity, Spec §Clarifications, §FR-008]

## Outcome-blindness and Safety

- [x] CHK008 Are the forbidden reads before X06 listed (spend ledger, cells file, lane-log result fields, MidiGenesis-out, rulings-2026-12-10.md, run outputs, holdout)? [Coverage, Spec §FR-007]
- [x] CHK009 Are no money, provider call, key use, build or binary stated? [Coverage, Spec §FR-010]
- [x] CHK010 Is the change rule after the fixing commit stated? [Coverage, Spec §FR-009]

## Uncertainty and Edge Cases

- [x] CHK011 Is a missing billing source required to give "uncertain", never an estimate, and is any token-based estimate kept apart and labelled? [Edge Case, Spec §FR-006, §Clarifications]
- [x] CHK012 Are shared-key periods, zero-token refusals, key-switch reruns and not-run holdout entries handled? [Coverage, Spec §Clarifications, §Edge Cases]
- [x] CHK013 Is a row with an unknown build id handled without guessing? [Edge Case, Spec §Edge Cases] (fixed)
- [x] CHK014 Is a cited file whose hash later changes handled (figure void until re-read)? [Edge Case, Spec §Edge Cases]

## Measurability

- [x] CHK015 Are the success criteria countable (0 figures before X06, 100% figures cited, 0 excluded values, PASS)? [Measurability, Spec §SC]

## Notes

- 15/15 ticked after two spec fixes: retry definition; unknown-build-id edge case.
