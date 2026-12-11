# Review Checklist: Document cut after X06 (RP-194)

**Purpose**: Unit tests for the requirements text (protected classes, deletion conditions, counting rule, safety, reader re-pointing, no archive copies)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text meets the item. Evaluated by the research agent at the research
lead's request (autonomous run); fixes made to the spec are marked (fixed).

## Requirement Completeness

- [x] CHK001 Are all five deletion conditions stated so that each can be judged yes or no per path? [Completeness, Spec §FR-002]
- [x] CHK002 Is every protected class listed (registered, frozen, parked, owner rule list) with its source? [Completeness, Spec §Terms, §FR-004]
- [x] CHK003 Are the parked records named by path rather than only by kind? [Gap, Spec §Terms] (fixed)
- [x] CHK004 Are the 19 research targets identified so "research count ≤ 19" is checkable? [Gap, Spec §Terms] (fixed)
- [x] CHK005 Are the columns of a deletion row and a wave record specified? [Completeness, Spec §US1, §Key Entities]

## Requirement Clarity

- [x] CHK006 Is the counting rule for "total < 40" defined with inclusions and exclusions? [Clarity, Spec §Terms]
- [x] CHK007 Is "per-path approval" defined so that a general go-ahead does not qualify? [Clarity, Spec §Terms, §Clarifications]
- [x] CHK008 Is "archive copy" defined so it can be detected in a wave change? [Clarity, Spec §Terms]
- [x] CHK009 Is "reader" defined consistently with RP-189? [Consistency, Spec §Terms]

## Safety and Outcome-blindness

- [x] CHK010 Is it stated that no deletion happens before X06 and the protocol commit? [Coverage, Spec §SC-001]
- [x] CHK011 Are holdout and `out/` paths excluded from listing and searching? [Coverage, Spec §Edge Cases]
- [x] CHK012 Is a recovery path defined when a wave breaks the governance/docs check (fix or revert, never force)? [Gap, Spec §FR-007] (fixed)
- [x] CHK013 Is the split between research edits and engineering re-points stated, with a rule when engineering is late? [Coverage, Spec §FR-008, §Clarifications]

## Scenario and Edge Coverage

- [x] CHK014 Are frozen records that name deleted paths handled without editing them? [Edge Case, Spec §Edge Cases]
- [x] CHK015 Is the shortfall case (targets not reached) defined without forcing deletions? [Edge Case, Spec §Clarifications, §SC-002]
- [x] CHK016 Is the one-home rule for spec files stated so `specs/` is out of the cut? [Consistency, Spec §Edge Cases]

## Measurability

- [x] CHK017 Are the success criteria countable (0 deletions before X06, 0 protected removed, 0 archive copies, 0 dangling readers, 100% approvals)? [Measurability, Spec §SC]
- [x] CHK018 Is plain English with no regex patterns required for the protocol and checks? [Coverage, Spec §FR-009]

## Added after tasks

- [x] CHK019 Is the record-survival review of R19-37 (byte-for-byte list signed at the wave commit) stated as a requirement with a measurable criterion? [Gap, Spec §FR-011, §SC-005] (fixed)

## Notes

- 19/19 ticked after four spec fixes (record-survival list added after tasks): parked record named by path, 19 targets tied to the RP-189 / a9 numbering,
  recovery by fix or `git revert` on a failed wave check.
