# Send Checklist: The Claude Code send window stays until the send has ended

**Purpose**: Judge the written requirements about stopping, closing and the end of the window during a send
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer finds the requirement well written. It doesn't mean that anything is built.

## Requirement Completeness

- [ ] CHK001 Is every way named in which a running send may end? [Completeness, Spec §FR-002]
- [ ] CHK002 Is the result defined for each way in which the window can end during a send? [Completeness, Spec §FR-006]
- [ ] CHK003 Are the words given that the person sees after Escape and after Stop? [Completeness, Spec §US1.1, §Assumptions]
- [ ] CHK004 Is it said what the call's record holds when the window is destroyed? [Completeness, Spec §US2.2]

## Requirement Clarity

- [ ] CHK005 Is "send" defined with a start and an end, and is it clear from when it is a call? [Clarity, Spec §Key Entities]
- [ ] CHK006 Is "before Claude Code has started" clear enough to decide whether a call is counted? [Clarity, Spec §FR-003]
- [ ] CHK007 Is the wait at the end of a destroyed window bounded by a figure? [Clarity, Spec §Clarifications, §FR-010]

## Requirement Consistency

- [ ] CHK008 Is the border to MG-4865 (what is said about a call) the same in both specs? [Consistency, Spec §Background]
- [ ] CHK009 Does the closing question of the studio agree with rulings 315 and 346 and with the other AI windows? [Consistency, Spec §FR-007]
- [ ] CHK010 Does the rule for an early Stop agree with MG-4805? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK011 Can each success criterion be measured by counting starts, calls or named results? [Measurability, Spec §SC-001 to §SC-004]
- [ ] CHK012 Has each functional requirement at least one acceptance scenario or edge case? [Traceability, Spec §FR-001 to §FR-010]

## Edge Case Coverage

- [ ] CHK013 Is an answer covered that arrives while the closing question is open? [Coverage, Spec §Edge Cases]
- [ ] CHK014 Are a second closing of the studio and Escape after Stop covered? [Coverage, Spec §Edge Cases]
- [ ] CHK015 Is the usage reading before a send kept apart from the send itself? [Coverage, Spec §Edge Cases]

## Dependencies & Assumptions

- [ ] CHK016 Is it stated that the consent text and the text shown before Send stay unchanged? [Completeness, Spec §FR-009]
- [ ] CHK017 Are the other windows with the same pattern named, with the feature that owns each? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these boxes and doesn't change them.
