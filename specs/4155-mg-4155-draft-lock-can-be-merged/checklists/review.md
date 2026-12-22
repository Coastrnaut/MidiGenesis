# Review Checklist: MG-4155 lock differences in a merge

**Purpose**: Requirements quality for the lock rule, preview/apply agreement, the doors, target-lock protection and replay.
**Created**: 2026-12-22
**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Lock rule

- [x] CHK001 Are all four lock kinds (track, note, chord, section) named, with their part keys? [Completeness, Spec FR-002, data-model] - met by FR-002 and data-model.md (lock:track/note/chord/section keys).
- [x] CHK002 Is the reference for a "lock difference" (common version or song) stated? [Clarity, Spec Clarifications Q3] - met by Clarifications Q3 (against the common version).
- [x] CHK003 Is the both-changed case defined with its own reason? [Coverage, Spec Clarifications Q1, FR-002] - met by Clarifications Q1 and FR-002 (both_changed).
- [x] CHK004 Is a new locked item's outcome defined? [Edge Case, Spec FR-003, US2 scenario 3] - met by FR-003 and US2 scenario 3.
- [x] CHK005 Is the case "a conflict answer takes the draft's value" covered for locks? [Coverage, Spec Clarifications Q2] - met by Clarifications Q2 and the FR-002 last sentence.

## Preview and apply

- [x] CHK006 Is "agree" defined measurably (a clean preview is followed by a stored version with the preview's token)? [Measurability, Spec FR-001, SC-001] - met by FR-001 and SC-001.
- [x] CHK007 Is the planted fault named for AC-1? [Acceptance, Spec US1 scenario 2, SC-004] - met by US1 scenario 2 and SC-004.

## Doors

- [x] CHK008 Are the doors listed, and is "the same" defined (score hash and left-out list)? [Clarity, Spec FR-004, SC-003, plan Doors] - met by FR-004 and plan Doors; SC-003 fixed to name every FR-004 door (it said three ways while FR-004 lists four).
- [x] CHK009 Is a promotion of a draft included? [Completeness, Spec FR-004] - met by FR-004; plan Doors now has a promotion row (it was missing).

## Protection and replay

- [x] CHK010 Is target-lock protection stated as unchanged, with a scenario? [Completeness, Spec FR-005, US4] - met by FR-005 and US4.
- [x] CHK011 Is replay of merges without lock differences required to be unchanged? [Replay, Spec FR-006, Edge Cases] - met by FR-006 and Edge Cases (last item).
- [x] CHK012 Is the chosen AC-2 outcome justified, and is the other outcome left to a later id? [Assumption, Spec Assumptions, research R1] - met by Assumptions and research R1.
