# Plan Locks Checklist: Plans and workbench proposals respect locked bars

**Purpose**: quality of the requirements for the refusals of preview, load and comparison
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written, not that it is implemented.

## Requirement Completeness

- [x] CHK001 Are all places that ask "does the song have locks" named? [Completeness, Spec §FR-001] - judged after a fix: FR-001 left out the commands that make a song from a plan; now named
- [x] CHK002 Is it stated what the refused preview shows besides the reason? [Completeness, Spec §FR-002, Clarifications] - judged after a fix: the outline was only in Clarifications; now in FR-002 and the contract
- [x] CHK003 Is the content of the record of locked material specified for locks that protect only part of a note? [Completeness, Spec §FR-005] - judged after a fix: FR-005 now says what a partial lock puts into the record
- [x] CHK004 Are unreadable region locks covered for plans and for proposals? [Completeness, Edge Cases] - first edge case: counts as locked, nothing that changes the song goes through

## Requirement Clarity

- [x] CHK005 Is "names the lock" defined by what the text holds? [Clarity, Spec §FR-002, Story 1] - story 1 scenario 1: name, bars and reason; FR-002: reason of the rule before saving, whose texts are pinned by MG-3558
- [x] CHK006 Is "inside" a locked section or region defined for a note that begins before it or ends after it? [Clarity, Spec §FR-005] - judged after a fix: FR-005 now says that any sounding part counts
- [x] CHK007 Is it clear which seed decides, that of the preview or that of Apply? [Clarity, Spec §FR-002, Edge Cases] - Clarifications, FR-002 and the edge case on a changed seed: Apply checks the song it is about to make

## Requirement Consistency

- [x] CHK008 Do FR-001 and the assumption about the command line agree? [Consistency, Conflict] - was a contradiction; the assumption now says which answer of the commands changes and why
- [x] CHK009 Do FR-006 (record unchanged) and FR-005 (record grows) exclude each other's cases? [Consistency] - FR-006 is limited to songs without locked sections and region locks, FR-005 to songs with them
- [x] CHK010 Does "what the lock allows stays allowed" agree with the clarification on phrases made anew? [Consistency, Edge Cases] - the clarification explains it: new notes are added and removed notes, which every region lock refuses

## Acceptance Criteria Quality

- [x] CHK011 Can "the same as before this change" be measured? [Measurability, Spec §FR-007, §SC-004] - byte for byte for songs without locks and for the record; same music for the other locks
- [x] CHK012 Are the three planted faults defined? [Measurability, Spec §SC-005] - SC-005 points to the three former faults; quickstart.md names them (Opened again and corrected 2026-12-23; right in the second reading of rechecks/round3-boxes-n.md: SC-005 says three, quickstart.md lists three faults, the box and its note say three.)

## Scenario and Edge Case Coverage

- [x] CHK013 Are both song forms covered for each refusal and each acceptance? [Coverage, Spec §SC-001, §SC-002] - story 1 scenarios 1 to 4, story 2 through the four places of SC-001 and SC-002; a comparison is the same function in both forms and approval is tested in both
- [x] CHK014 Is the state of song, undo steps and stored versions after a refusal specified? [Coverage, Exception Flow] - judged after a fix: new edge case for song, undo steps and versions
- [x] CHK015 Is a song with several locks of different kinds addressed? [Coverage, Edge Cases] - edge case on a track lock with a region lock: each is named

## Non-Functional Requirements and Assumptions

- [x] CHK016 Is the extra work of a preview bounded so that typing does not slow down? [Performance, Spec §FR-002] - FR-002: no song is made while typing; plan.md bounds the preview to one more compile, only with locks
- [x] CHK017 Is it stated that nothing is sent and the rule itself is not changed? [Assumption] - Assumptions, first and last entry

## Notes

- `/speckit-implement` reads these marks and does not change them.
