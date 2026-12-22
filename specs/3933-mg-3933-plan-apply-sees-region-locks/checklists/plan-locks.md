# Plan Locks Checklist: Plans and workbench proposals respect locked bars

**Purpose**: quality of the requirements for the refusals of preview, load and comparison
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written, not that it is implemented.

## Requirement Completeness

- [ ] CHK001 Are all places that ask "does the song have locks" named? [Completeness, Spec §FR-001]
- [ ] CHK002 Is it stated what the refused preview shows besides the reason? [Completeness, Spec §FR-002, Clarifications]
- [ ] CHK003 Is the content of the record of locked material specified for locks that protect only part of a note? [Completeness, Spec §FR-005]
- [ ] CHK004 Are unreadable region locks covered for plans and for proposals? [Completeness, Edge Cases]

## Requirement Clarity

- [ ] CHK005 Is "names the lock" defined by what the text holds? [Clarity, Spec §FR-002, Story 1]
- [ ] CHK006 Is "inside" a locked section or region defined for a note that begins before it or ends after it? [Clarity, Spec §FR-005]
- [ ] CHK007 Is it clear which seed decides, that of the preview or that of Apply? [Clarity, Spec §FR-002, Edge Cases]

## Requirement Consistency

- [ ] CHK008 Do FR-001 and the assumption about the command line agree? [Consistency, Conflict]
- [ ] CHK009 Do FR-006 (record unchanged) and FR-005 (record grows) exclude each other's cases? [Consistency]
- [ ] CHK010 Does "what the lock allows stays allowed" agree with the clarification on phrases made anew? [Consistency, Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK011 Can "the same as before this change" be measured? [Measurability, Spec §FR-007, §SC-004]
- [ ] CHK012 Are the two planted faults defined? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [ ] CHK013 Are both song forms covered for each refusal and each acceptance? [Coverage, Spec §SC-001, §SC-002]
- [ ] CHK014 Is the state of song, undo steps and stored versions after a refusal specified? [Coverage, Exception Flow]
- [ ] CHK015 Is a song with several locks of different kinds addressed? [Coverage, Edge Cases]

## Non-Functional Requirements and Assumptions

- [ ] CHK016 Is the extra work of a preview bounded so that typing does not slow down? [Performance, Spec §FR-002]
- [ ] CHK017 Is it stated that nothing is sent and the rule itself is not changed? [Assumption]

## Notes

- `/speckit-implement` reads these marks and does not change them.
