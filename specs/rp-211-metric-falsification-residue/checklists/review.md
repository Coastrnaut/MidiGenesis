# Review Checklist: Metric-falsification residue (RP-211)

**Purpose**: Unit tests for the requirements text (pre-registration of list and directions, falsification rule,
independence from metric code, no quality claim, outcome-blindness)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text meets the item. Evaluated by the research agent at the research
lead's request (autonomous run); fixes made to the spec are noted.

## Requirement Completeness

- [x] CHK001 Is the residue list required with its inclusion basis and the excluded named metrics with their covering entry? [Completeness, Spec §FR-002]
- [x] CHK002 Is the out-of-scope remainder counted and justified? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK003 Are all fields of a planted case (base, edit, construct change, direction, independent check, side effects, blind spot) required? [Completeness, Spec §FR-004]
- [x] CHK004 Is the scoring command, seed and repeat rule specified? [Completeness, Spec §FR-011]

## Requirement Clarity

- [x] CHK005 Is "falsified on this case" defined with a numeric move threshold and the unknown case? [Clarity, Spec §FR-005]
- [x] CHK006 Is "residue" defined by registered designs only, not by results? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK007 Is the source of the expected direction (construction, hand count, MG-1047 oracle; never the metric's code) stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 Do the counts agree (21 named - 2 covered = 19) across Clarifications, FR-002, SC-001 and SC-002? [Consistency]
- [x] CHK009 Is the verdict wording consistent between US3 and FR-005/FR-008? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..SC-004 countable from the record? [Measurability, Spec §SC]

## Scenario and Edge Case Coverage

- [x] CHK011 Are side effects of edits, refused fixtures, metric preconditions, registry changes and late additions addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is a base at the metric's bound (no room to move) addressed? [Gap, Spec §Edge Cases] (fixed: bases built with room, stated per row)
- [x] CHK013 Are known rev12 blind spots handled without dropping the metric? [Coverage, Spec §Clarifications]

## Outcome-blindness, Material and Claims

- [x] CHK014 Are forbidden reads (entry results, run files, rulings file, holdout) and forbidden actions named? [Coverage, Spec §FR-009]
- [x] CHK015 Is the fixture material required to be new, research-written and free of RC1, R6-004, sealed or copied music? [Coverage, Spec §FR-007]
- [x] CHK016 Is every quality claim excluded? [Coverage, Spec §FR-008, §SC-004]

## Notes

- 16/16 ticked after one spec fix (CHK012).
