# Money Checklist: factory plan takes the unsent songs of an old run folder itself

**Purpose**: are the requirements about double and missing payment complete, clear and testable?
**Created**: 2026-12-31
**Feature**: [spec.md](../spec.md)

**Note**: The boxes belong to an independent reader, not to the building agent (tick rule).

## Requirement Completeness

- [x] CHK001 Is every state of a song in the old folder (unsent, uncertain, sent, taken) defined, with what each folder may do with it? [Completeness, Spec FR-001, FR-002, FR-005]
- [x] CHK002 Is every way in which the old folder can start a song named (run, rerun, interleave)? [Completeness, Spec FR-005]
- [x] CHK003 Is it defined what the person approves about the songs taken over? [Completeness, Spec FR-004]
- [x] CHK004 Is it defined which songs a later command on the new folder uses? [Completeness, Spec FR-009]

## Requirement Clarity

- [x] CHK005 Is the order of the note and the approval stated without a second reading? [Clarity, Spec FR-006]
- [x] CHK006 Is "surely unsent" tied to one rule, the one of MG-5375? [Clarity, Spec FR-001]
- [x] CHK007 Is it clear that a refused approval approves nothing? [Clarity, Spec FR-006, FR-007]

## Requirement Consistency

- [x] CHK008 Do the texts agree with MG-5375, which still says that only one folder was looked at? [Consistency, Spec FR-010]
- [x] CHK009 Are the rules for a repeated approval consistent with those for a moved or deleted folder? [Consistency, Spec Edge Cases]

## Acceptance Criteria Quality

- [x] CHK010 Can "at most once in all" be counted for each stop and both orders? [Measurability, Spec SC-002]
- [x] CHK011 Does each planted fault name the rule that it breaks? [Traceability, Spec SC-005]

## Scenario and Edge Case Coverage

- [x] CHK012 Is a stop before, between and after the two steps covered? [Coverage, Spec FR-008]
- [x] CHK013 Is a song sent from the old folder between planning and approval covered? [Coverage, Spec FR-007]
- [x] CHK014 Is an unreadable note covered on the safe side? [Edge Case, Spec Edge Cases]
- [x] CHK015 Is it covered that two new plans want the same songs? [Coverage, Spec User Story 2]
- [x] CHK016 Is what isn't covered (a copy of the old folder, a lost new folder) said openly? [Coverage, Spec Edge Cases]

## Dependencies and Assumptions

- [x] CHK017 Is it said that this feature and MG-5375 join only together? [Dependency, Spec Assumptions]
- [x] CHK018 Is it said that withdrawing the approval opens nothing in the old folder? [Assumption, Spec Assumptions]
