# Infill Controls Requirements Checklist: MG-1496

**Purpose**: Unit tests for the requirements of the infill controls (range, busyness, density, polyphony)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are all four controls named with their units and value ranges? [Completeness, Spec §FR-001, §Edge Cases]
- [x] CHK002 - Is the rule for a note outside the range (fold or leave out, tie-break) stated? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the order in which the controls apply stated? [Completeness, Spec §FR-006]
- [x] CHK004 - Are report counts listed for each control? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 - Is "per-bar density" defined (one value or one per regenerated bar; what is counted)? [Clarity, Spec §FR-004]
- [x] CHK006 - Is "busyness" quantified (fraction of sixteenth positions, floor)? [Clarity, Spec §FR-003]
- [x] CHK007 - Is "sounding" defined for polyphony, including a note that ends at the start? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is position strength defined for the thinning order? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK009 - Is the relation to the existing context-arm hard register stated without conflict? [Consistency, Spec §Clarifications]
- [x] CHK010 - Do the kept-note rules agree between FR-005 and the edge cases (count toward polyphony, not density)? [Consistency, Spec §FR-005, §Edge Cases]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are invalid values and the refusal code listed exhaustively, with the song unchanged? [Exception Flow, Spec §Edge Cases, §FR-008]
- [x] CHK012 - Are zero density, zero busyness and drum parts with a range covered? [Edge Case, Spec §Edge Cases, §US1 scenario 3]
- [x] CHK013 - Is the no-controls behaviour specified as identical? [Coverage, Spec §US3, §FR-009]

## Measurability and Assumptions

- [x] CHK014 - Can each limit be verified per bar from the result alone? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK015 - Is the out-of-scope surface (studio, CLI, MCP) stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
