# Lock Safety Checklist: Every command that writes a song checks all locks before saving

**Purpose**: Are the requirements complete and clear enough to keep every lock?
**Created**: 2026-12-13
**Feature**: [spec.md](../spec.md)

A tick means that the requirement is well written, not that the code is done.

## Requirement Completeness

- [x] CHK001 Is every command that writes a song named, with what it does today for each kind of lock? [Completeness, Spec "The commands today"]
- [x] CHK002 Is there a reason for each command that is not checked? [Completeness, Spec "The commands today"]
- [x] CHK003 Are all five kinds of lock (track, note, chord, section, region) in the rule? [Completeness, Spec FR-001]
- [x] CHK004 Is it written what the rule does not compare? [Completeness, Spec "Limits"]

## Requirement Clarity

- [x] CHK005 Is it clear for each command whether it keeps or refuses? [Clarity, Spec FR-003..FR-007]
- [x] CHK006 Is the content of a refusal defined (lock, bars, tracks, what to do, codes)? [Clarity, Spec FR-002]
- [x] CHK007 Is "before saving" exact for a command that writes two files? [Clarity, Spec FR-005]

## Requirement Consistency

- [x] CHK008 Do the dry run and the preview have the same rule as the real change? [Consistency, Spec FR-005]
- [x] CHK009 Is the advice "leave that section out" possible to follow in every command that gives it? [Consistency, Spec FR-007]

## Acceptance Criteria Quality

- [x] CHK010 Can "songs without locks are as before" be measured? [Measurability, Spec SC-002]

## Edge Case Coverage

- [x] CHK011 Are unreadable region locks, lost locks, and many touched locks covered? [Coverage, Spec "Edge Cases"]
- [x] CHK012 Are notes that cross the border of locked bars covered, in both directions? [Coverage, Spec FR-003]

## Review

2026-12-13, read against spec, plan and contract. Two items failed at first and the spec was changed:

- CHK009: the compiler numbers generated notes anew and the rule compares numbers, so a base with a locked section would have been refused always. FR-007 now says that unchanged bars pass; the plan (Design 5) says how.
- CHK008: the MCP preview was not in the spec; FR-005 now has it.
