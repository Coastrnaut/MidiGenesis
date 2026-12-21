# Tool Contract Checklist: Harmonize tool for AI sessions

**Purpose**: Check that the requirements for the tool are complete and clear
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written, not that the work is done.

## Proposal only

- [x] CHK001 Is "changes nothing" defined for the open song, its revision and files? [Clarity, Spec §FR-003]
- [x] CHK002 Is it stated who accepts a proposal and that the tool cannot? [Completeness, Spec §Assumptions]
- [x] CHK003 Is the relation between the chord track and the written plan stated? [Clarity, Spec §FR-008]

## Same as the command

- [x] CHK004 Is "the same chord track" defined by named properties that can be compared? [Measurability, Spec §FR-002]
- [x] CHK005 Are the options and their defaults tied to the command's? [Consistency, Spec §FR-001]
- [x] CHK006 Is it stated that the command's own output must not change? [Completeness, Spec §FR-007]

## Refusals and locks

- [x] CHK007 Are all refusals listed with a code and "nothing stored"? [Coverage, contracts/melody-harmonize.md]
- [x] CHK008 Is the behaviour for locked chords, sections, regions and a locked melody stated? [Edge Case, Spec §Edge Cases, §Clarifications]
- [x] CHK009 Is a call that runs into the time limit covered? [Gap]
- [x] CHK010 Are two tracks with one name covered? [Edge Case, Spec §Edge Cases]

## Privacy and records

- [x] CHK011 Is it stated that no text sent to a provider changes and that nothing is sent anywhere? [Completeness, Spec §Assumptions]
- [x] CHK012 Is a failing case named for each part of the acceptance criterion? [Acceptance Criteria, Spec §SC-002]

## Review

Reviewed 2026-12-21 against the spec, plan and contract. CHK002, CHK009 and CHK011 were not met at first; the acceptance rule, the
time limit and "nothing is sent" were added to the spec. FR-009 (plain names) was added in the same review.
