# Review Checklist: Exploratory lane closeout reports (RP-207)

**Purpose**: Unit tests for the requirements text (outcome-blindness, no pooling, billed vs booked, P1 field list)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text meets the item. Evaluated by the research agent at the research
lead's request (autonomous run); fixes made to the spec are noted.

## Requirement Completeness

- [x] CHK001 Is every lane in scope named (RR-1..RR-5, T1b L1-L6 incl. L2, P3, O, P5, P2) and P1 excluded from closeouts? [Completeness, Spec §FR-001, §Context]
- [x] CHK002 Are the label, field table, sentences, status and placeholder count required per section? [Completeness, Spec §FR-002]
- [x] CHK003 Is a post-fill wording check required, so forbidden sentences are caught? [Gap, Spec §FR-010] (fixed)
- [x] CHK004 Is the channel for lead asks named? [Gap, Spec §FR-011] (fixed)

## Requirement Clarity

- [x] CHK005 Is "process fact" defined, with what research may not read itself? [Clarity, Spec §Clarifications, §FR-008]
- [x] CHK006 Is "fixed before first use" for the P1 field list defined (lead's commit sha, citations carry it)? [Clarity, Spec §FR-005, §FR-006]
- [x] CHK007 Is the placeholder count rule for the frozen ring's repeated tables stated? [Ambiguity, Spec §SC-001] (fixed)

## Requirement Consistency

- [x] CHK008 Is the single allowed pooled row (O + P2) consistent between Edge Cases, FR-004 and SC-004? [Consistency]
- [x] CHK009 Is billed vs booked consistent with b134 §0 (billed from wire logs, booked labelled beside it)? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..SC-006 countable from the files and git? [Measurability, Spec §SC]

## Scenario and Edge Case Coverage

- [x] CHK011 Are cut lanes, refusals and reruns, 429s, share-vs-ring gaps and disagreeing facts addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is the state of a lane that has not ended defined (shell stays open)? [Coverage, Spec §US2 AS3]

## Outcome-blindness and Safety

- [x] CHK013 Are forbidden reads (run folders, cells, lane-log results, rulings file, holdout) and musical metrics excluded? [Coverage, Spec §FR-008]
- [x] CHK014 Are no-commit, no-money and no-build limits stated? [Coverage, Spec §FR-009]

## Notes

- 14/14 ticked after three spec fixes (FR-010, FR-011, SC-001 wording; SC-006 added).
