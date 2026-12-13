# Review Checklist: Add one part to a song

**Purpose**: Quality of the requirements: what stays the same, refusals, what the person is told, and whether it can be decided
**Created**: 2026-12-13 with `/speckit-checklist`
**Feature**: [spec.md](../spec.md)

**Note**: An item is ticked when the requirement is well written, not when the work is done.

## Requirement Completeness

- [ ] CHK001 Are all choices of the person and their defaults given? [Completeness, Spec §Clarifications]
- [ ] CHK002 Is the content of the answer complete? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK003 Is "every other part stays the same" given by what is compared: notes, controls, settings? [Clarity, Spec §FR-002]
- [ ] CHK004 Is it clear which sound the new part gets? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK005 Do SC-002 (all notes are chord notes) and the free choice of the engine agree? [Consistency, Spec §SC-002]

## Scenario Coverage

- [ ] CHK006 Are locked sections, a song without sections, without chords and without a free channel covered? [Coverage, Spec §Edge Cases]
- [ ] CHK007 Is every refusal named together with what the person can do? [Exception Flow, Spec §Edge Cases]
- [ ] CHK008 Is it stated what a key or metre change inside the song means for the new part? [Coverage, Gap]

## Acceptance Criteria Quality

- [ ] CHK009 Can "the song is unchanged until accepted" be decided by a hash? [Measurability, Spec §SC-003]

## Notes
