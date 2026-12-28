# Waiting Edit Checklist: A proposal is made on the song with the edit that is still waiting

**Purpose**: Review the quality of the requirements, not the code
**Created**: 2026-12-28
**Feature**: [spec.md](../spec.md)

**Ownership**: a reviewer ticks these boxes. `[x]` means that the requirement is written well enough, not that the work is done.

## The state before the command

- [ ] CHK001 Is "waiting edit" defined so that two readers mean the same state? [Clarity, Spec §Key Entities]
- [ ] CHK002 Is it specified how a test makes sure that the edit still waits when the command starts? [Completeness, Spec §FR-002]
- [ ] CHK003 Is it stated why a stored edit, or one under way, would prove nothing? [Coverage, Spec §Edge Cases]
- [ ] CHK004 Is the time that the extension needs addressed against the pause before storing? [Edge Case, Spec §Edge Cases]

## What is checked

- [ ] CHK005 Is it defined for both commands how "made on the song with the edit" is recognised? [Clarity, Spec §FR-003]
- [ ] CHK006 Can the motif's result tell the changed motif from the unchanged one? [Measurability, Spec §FR-004]
- [ ] CHK007 Do the acceptance scenarios and FR-003 and FR-004 say the same? [Consistency]
- [ ] CHK008 Is what the person sees named, beside what the checker sees? [Coverage, Spec §User Stories]

## Red and its limits

- [ ] CHK009 Are the red and the green program named exactly? [Clarity, Spec §FR-005]
- [ ] CHK010 Is it said openly, for each command, whether red is possible on Windows, and why? [Completeness, Spec §Limits]
- [ ] CHK011 Is what wasn't tried marked as not tried? [Assumption, Spec §Limits, §Assumptions]
- [ ] CHK012 Are the success criteria countable? [Acceptance Criteria, Spec §SC-001 to SC-003]

## Scope

- [ ] CHK013 Is it excluded that the program changes? [Completeness, Spec §FR-006]
- [ ] CHK014 Is the case of a refused edit that is kept named as not included? [Coverage, Spec §Assumptions]

## Notes

- The boxes stay open; the lead has them ticked from outside.
- The author's reading: all 14 met. CHK005 was not at first: an extension's proposal doesn't show its song. FR-003 now says
  that accepting it is the check there.
