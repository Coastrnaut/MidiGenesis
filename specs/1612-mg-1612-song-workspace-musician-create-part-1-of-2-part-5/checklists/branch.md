# Branch Checklist: Branch from a favourite without stopping playback

**Purpose**: Requirements quality for behaviour, refusals, nothing-stored rules and test naming
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met (reviewed by the slot agent under the owner's
standing rule that every item is evaluated before analyze); it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is 'favourite version' defined? [Completeness, Spec §Input, §Clarifications]
- [x] CHK002 - Are all parts of the playback state that must not change listed? [Completeness, Spec §FR-003]
- [x] CHK003 - Is what is written to the song limited and listed? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK004 - Is 'shows the new branch as active' expressed as session state with name and id? [Clarity, Spec §FR-002]
- [x] CHK005 - Is the case 'nothing is playing' specified? [Clarity, Spec §Edge Cases, §Clarifications]

## Requirement Consistency

- [x] CHK006 - Is the active branch consistently session state, never song history? [Consistency, Spec §Key Entities, §Clarifications]

## Acceptance Criteria Quality

- [x] CHK007 - Do the outcomes cover both AC fail conditions (playback switches; branch not shown)? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK008 - Is the ledger test name stated? [Traceability, Spec §Input]

## Scenario Coverage

- [x] CHK009 - Are refusals stated to leave view, playback and song unchanged? [Coverage, Spec §FR-005, §US2]

## Notes

- Reviewed against spec.md, plan.md and contracts/ on 2026-12-18; gaps found (refusal codes, refused-apply state,
  cross-branch apply, chords at clip ends, version reasons, other-branch accept) were written into the specs before ticking.
