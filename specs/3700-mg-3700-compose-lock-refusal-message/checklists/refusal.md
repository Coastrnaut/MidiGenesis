# Refusal and No-Write Checklist: Compose refusal on a locked song names the lock (MG-3700)

**Purpose**: Unit tests for the requirements on the refusal message, the no-write rule and unchanged lock-free songs
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied, not that code is done.

## Requirement Completeness

- [x] CHK001 Is the refusal code named? [Completeness, Spec FR-001]
- [x] CHK002 Is the wording given for every lock kind (chord, track, note, section, region)? [Completeness, Spec FR-002, data-model]
- [x] CHK003 Are "how many more", "nothing was written" and the way on required in the message? [Completeness, Spec FR-003]
- [x] CHK004 Is the exit code stated (unchanged, 7) for text and JSON output? [Completeness, Spec FR-006]
- [x] CHK005 Is it stated that no override is added and lock rules are unchanged? [Completeness, Spec FR-007]

## Requirement Clarity

- [x] CHK006 Is "nothing written" defined (no draft, no branch, no version)? [Clarity, Spec FR-001]
- [x] CHK007 Is the bar number's base stated (1-based)? [Clarity, Spec FR-002]
- [x] CHK008 Is "the new song's chord" defined (the song compose would write for the same request and seed)? [Clarity, Assumptions]
- [x] CHK009 Is the order that decides the "first" locked item fixed? [Clarity, Spec Edge Cases]

## Requirement Consistency

- [x] CHK010 Do the clarifications (any lock refuses; shared workflow; exit 7) agree with FR-001, FR-006 and the edge cases? [Consistency]
- [x] CHK011 Does the contract's example message match FR-002/FR-003 and the data model? [Consistency, contracts/compose-locked.md]

## Scenario and Edge Case Coverage

- [x] CHK012 Is a lock the new song would keep covered? [Edge Case, Spec Edge Cases]
- [x] CHK013 Is "no chord at that bar in the new song" covered? [Edge Case, Spec Edge Cases]
- [x] CHK014 Is the MCP song tool's behaviour covered? [Coverage, Spec Edge Cases, Clarifications]

## Acceptance Criteria Quality

- [x] CHK015 Can "nothing written" be measured (identical history listing before and after)? [Measurability, Spec SC-001]
- [x] CHK016 Can byte-identity for lock-free songs be measured (existing pinned compose tests unchanged)? [Measurability, Spec SC-002]
- [x] CHK017 Is the planted old message case stated with its expected result (the check fails)? [Measurability, Spec US3, SC-003]

## Notes

- Reviewed 2026-12-18 (autonomous). Fixed before ticking: SC-001 now defines "history unchanged" as an identical listing of every branch and version.
