# Compare Checklist: MG-3485 three-list comparison

**Purpose**: Requirement quality for the three lists and the planted edits
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Is every field of each list named (notes, notation, expression)? [Completeness, Spec §FR-002..FR-004]
- [x] CHK002 Is a planted edit defined for every kind named in AC-1 (spelling, ties, metre, velocity, controllers, small timing, notes)? [Completeness, Spec §US1]

## Requirement Clarity

- [x] CHK003 Is the small-timing tolerance quantified, including its edge? [Clarity, Spec §FR-004, §Clarifications]
- [x] CHK004 Is the ties rule defined (what is counted, when it is compared)? [Clarity, Spec §FR-003]
- [x] CHK005 Is how spelling is represented stated, given the song has no per-note spelling? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK006 Do the edge cases agree with FR-005 that each edit is listed once (moved notes do not also list ties)? [Consistency, Spec §Edge Cases]
- [x] CHK007 Is tempo and articulation placement consistent between FR-004 and the edge cases? [Consistency]

## Acceptance Criteria Quality

- [x] CHK008 Is "own list only" measurable (exactly one list non-empty per planted edit)? [Measurability, Spec §SC-001]
- [x] CHK009 Is determinism (sort order) stated so results can be compared exactly? [Measurability, Spec §FR-005]

## Scenario and Edge Case Coverage

- [x] CHK010 Are added, removed and track-moved notes covered? [Coverage, Spec §Edge Cases]
- [x] CHK011 Is the identical-pair case defined? [Coverage, Spec §SC-002]

## Non-Functional

- [x] CHK012 Are the read-only, offline and Qt-free constraints stated? [Non-Functional, Spec §FR-007]
- [x] CHK013 Is the relation to the existing MG-383 diff stated (unchanged)? [Dependency, Spec §SC-003]
