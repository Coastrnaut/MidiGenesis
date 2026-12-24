# Playback Requirements Checklist: The album panel plays the selected boundary range

**Purpose**: Unit tests for the requirements of MG-3946 (boundary list, what is played and where it stops, no-device
refusal, stale ranges, one player, accessibility)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the code is
done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 Is the source of the boundary rows (which song version of which track) specified? [Completeness, Spec §FR-001] (reader ae11, 2026-12-23: right)
- [x] CHK002 Is the exact wording of a row specified for declared and proposed boundaries, with and without a novelty reading? [Completeness, Spec §US1] (reader ae11, 2026-12-23: right)
- [x] CHK003 Are all empty-list lines specified (no track chosen, no album, no music, no boundaries)? [Completeness, Spec §Edge Cases, Clarifications] (reader ae11, 2026-12-23: right)
- [x] CHK004 Is what is played specified exactly (which range width, which notes, where time 0 lies)? [Completeness, Spec §FR-002] (reader ae11, 2026-12-23: right)
- [x] CHK005 Are the playing and refusal status wordings specified exactly? [Completeness, Spec §US1, §FR-005] (reader ae11, 2026-12-23: right)

## Requirement Clarity

- [x] CHK006 Is "stops at the range's end" defined with a measurable point (which length, on which clock)? [Clarity, Spec §FR-003, Clarifications] (reader ae11, 2026-12-23: right)
- [x] CHK007 Is "nothing is loaded" on a refusal defined in terms of the player's owner and material? [Clarity, Spec §US2] (reader ae11, 2026-12-23: right)
- [x] CHK008 Is it defined what happens to notes that start inside the range but last past its end? [Clarity, Gap] (reader ae11, 2026-12-23: right)
- [x] CHK009 Is it defined which interactions count as "selecting a row" (click, keyboard, Enter to replay)? [Clarity, Clarifications] (reader ae11, 2026-12-23: right)

## Requirement Consistency

- [x] CHK010 Do the spec, data model and contract use the same row and status wording? [Consistency] (reader ae11, 2026-12-23: right)
- [x] CHK011 Is the one-player rule (the panel's audition replaces another audition) consistent with the refusal path, which must leave the player untouched? [Consistency, Spec §Assumptions, §FR-005] (reader ae11, 2026-12-23: right)

## Acceptance Criteria Quality

- [x] CHK012 Can "the range matches the core report" be measured entry by entry (bars, times, excerpt)? [Measurability, Spec §SC-001, §SC-002] (reader ae11, 2026-12-23: right)
- [x] CHK013 Is the existing album panel behaviour protected by a criterion? [Acceptance Criteria, Spec §SC-004] (reader ae11, 2026-12-23: right)

## Scenario and Edge Case Coverage

- [x] CHK014 Is the behaviour after a song or album change specified (rebuilt list, loaded range released)? [Coverage, Spec §Edge Cases] (reader ae11, 2026-12-23: right)
- [x] CHK015 Is a device failure at the moment playback starts covered, not only a missing device found before loading? [Coverage, Spec §FR-005] (reader ae11, 2026-12-23: right)
- [x] CHK016 Is the clamped range at the song's edge covered? [Edge Case, Spec §Edge Cases] (reader ae11, 2026-12-23: right)
- [x] CHK017 Is it specified what the panel shows when another owner takes the player while the range plays? [Coverage, Gap] (reader ae11, 2026-12-23: right)

## Non-Functional Requirements

- [x] CHK018 Are accessibility requirements stated for the boundary list (accessible name, rows as text)? [Accessibility, Spec §FR-001] (reader ae11, 2026-12-23: right)
- [x] CHK019 Is it stated that nothing is written to the song or album and nothing is sent? [Safety, Spec §FR-006] (reader ae11, 2026-12-23: right)
- [x] CHK020 Is it stated that no listening or speaker claim is made by the tests? [Honesty, Spec §Assumptions] (reader ae11, 2026-12-23: right)

## Dependencies & Assumptions

- [x] CHK021 Are the core dependencies (boundary report, play range, excerpt, album read) named and marked unchanged? [Dependency, Spec §Assumptions] (reader ae11, 2026-12-23: right)

## Notes

- Reviewed 2026-12-22 against spec, plan, research, data model and contract. First pass: CHK008, CHK011, CHK014 and
  CHK017 failed (notes lasting past the end, the check before the claim, changes only in Edge Cases, a takeover by
  another owner not covered); CHK010 had one wording drift ("x.xx"). Fixed by FR-003, FR-005, FR-007 and the data model
  and contract; second pass 21/21.
