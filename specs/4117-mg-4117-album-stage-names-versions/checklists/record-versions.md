# Record Versions Checklist: Album stage names versions and bibles (MG-4117)

**Purpose**: Unit tests for the requirements on receipts, older revisions, --check and old records
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the criterion; it says nothing about code.

## Requirement Completeness

- [x] CHK001 - Is the rule that finds "the bible a song was made under" stated so that one answer follows? [Completeness, Spec §FR-001, Assumptions]
- [x] CHK002 - Is the receipt of a song without a version (missing) defined for song_version and bible? [Completeness, Spec §Edge Cases]
- [x] CHK003 - Are the new top-level fields of version 3 named with their meaning? [Completeness, Spec §Key Entities]
- [x] CHK004 - Are all `--check` answers (readable, refused, unreadable, wrong usage) given with exit codes? [Completeness, Spec §FR-004, Contract]

## Requirement Clarity

- [x] CHK005 - Is "unknown" given as a fixed word, and when it is used? [Clarity, Spec §FR-001]
- [x] CHK006 - Is "says that the songs are today's" given as exact output (field and note)? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK007 - Is it clear which reasons a refused file can carry? [Clarity, Contract]

## Requirement Consistency

- [x] CHK008 - Do the reader rules for v1/v2 (other_bible) and v3 (earlier bible accepted) agree across spec, data model and contract? [Consistency]
- [x] CHK009 - Does the plan's songless row change agree with "check opens no project" and with "a record needs a project"? [Consistency, Plan §Complexity Tracking]
- [x] CHK010 - Does the MG-4154 dependency (stored song version) agree with the bible rule? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK011 - Does every AC have a planted fault named in FR-007 and in the quickstart? [Coverage, Spec §FR-007]
- [x] CHK012 - Are SC-001..005 countable from the tests' output? [Measurability]

## Scenario and Edge Case Coverage

- [x] CHK013 - Is a song edited after add-track covered (bible unknown, new version named)? [Coverage, Spec §US1-2, US2-2]
- [x] CHK014 - Is a bible changed twice covered? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is a song added before MG-4154 covered? [Edge Case, Spec §Edge Cases]

## Constraints and Dependencies

- [x] CHK016 - Is it stated that versions 1 and 2 writers are not changed and no record is rewritten? [Assumption, Clarifications]
- [x] CHK017 - Is it stated that the MGL schema and grammar are not changed? [Assumption, Spec §Assumptions]
- [x] CHK018 - Is it stated which song kinds the record covers (every track of the album with a song branch, whatever added it)? [Coverage, Gap]

## Notes

- Review 2026-12-22: CHK018 needed the song kinds in Assumptions first; the other 17 items were met by spec, clarifications,
  data model and contract. `/speckit-implement` reads these markers and does not change them.
