# Privacy Requirements Checklist: MG-4734 The first look for a local model server carries no key

**Purpose**: Requirements quality for the stored local-server key
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: `[X]` means the reviewer found the requirement well written, not that the code is done. Reviewed 2026-12-25 by the feature
agent under CLAUDE.md ("Review checklists before implement").

## Requirement Completeness

- [X] CHK001 Is every way to start a first look listed? [Completeness, Spec §Clarifications, plan §Callers]
- [X] CHK002 Are the moments without any look (start, reopen) specified? [Completeness, Spec §US1-3, §SC-004]
- [X] CHK003 Are the places that may still send the key named? [Completeness, Spec §FR-007]

## Requirement Clarity

- [X] CHK004 Is "the person picked the server" defined by one action? [Clarity, Spec §Clarifications]
- [X] CHK005 Is "the address it was stored for" exact (host and port, `localhost` differs)? [Clarity, Spec §Edge Cases]
- [X] CHK006 Is the choice between two protected servers unambiguous? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [X] CHK007 Is the replaced requirement of MG-589 named? [Consistency, Spec §Background]
- [X] CHK008 Do the gates of MG-589 stay in force for both looks? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [X] CHK009 Can each success criterion be counted from recorded requests? [Measurability, Spec §SC-001..SC-004]
- [X] CHK010 Is the plant that must turn the tests red specified? [Measurability, Spec §FR-009]

## Scenario and Edge Case Coverage

- [X] CHK011 Is a wrong key covered, without a repeat by itself? [Coverage, Spec §Edge Cases, §FR-004]
- [X] CHK012 Is the missing key covered? [Coverage, Spec §US2-3]
- [X] CHK013 Is a changed program on the same address stated as a limit? [Edge Case, Spec §Edge Cases]

## Dependencies & Assumptions

- [X] CHK014 Is it stated that the studio has no field for this key? [Assumption, Spec §Assumptions]
- [X] CHK015 Is the question "look at all before consent" left to its own feature? [Dependency, Spec §Assumptions]
