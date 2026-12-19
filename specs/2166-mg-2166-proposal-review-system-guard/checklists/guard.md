# Proposal Guard Requirements Checklist: MG-2166

**Purpose**: Requirements-quality review of the proposal guard (dependency conflicts, instrument range, duplicate notes; preview and apply)
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-writing criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Are the three deferral reasons (write overlap, shared note, read dependency) named as the only ones? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is it stated which proposed values are range-checked (added notes, modified pitches) and which are not (velocity-only changes)? [Completeness, Spec §FR-002, US2 scenario 2]
- [ ] CHK003 - Are the "preview" and "apply" moments each named with the path that runs the check? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK004 - Is "outside the range" defined against a named source (the catalogued range of the track's own program) rather than a vague "playable"? [Clarity, Spec §FR-002, Clarifications]
- [ ] CHK005 - Is "duplicate note" defined by exact fields (track, start, pitch) and by which side must be touched by the proposal? [Clarity, Spec §FR-004]
- [ ] CHK006 - Is the refusal message content specified (instrument, pitch, range as names and numbers)? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK007 - Do the edge cases (removed note as partner, base duplicates) agree with FR-004 and the clarification? [Consistency, Spec §Edge Cases]
- [ ] CHK008 - Is the AC-1 statement (no product change) consistent with FR-001 and the assumptions? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK009 - Are SC-001..SC-003 countable (100% of planted cases) and tied to named scenarios? [Measurability, Spec §SC]
- [ ] CHK010 - Is a regression criterion stated for the existing proposal-check suites? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Are boundary pitches (exactly the lowest and highest) covered as accepted? [Edge Case, Spec §SC-002]
- [ ] CHK012 - Are drum tracks and uncatalogued programs explicitly excluded? [Coverage, Spec §US2 scenario 3]
- [ ] CHK013 - Is a move of an existing note onto another note covered as a duplicate? [Coverage, Spec §US3 scenario 2]

## Non-Functional and Constraints

- [ ] CHK014 - Is the rule that messages are fixed program text (never model text) stated? [Security, Spec §FR-007]
- [ ] CHK015 - Is the Qt-free, offline core constraint stated? [Constraint, Spec §FR-008]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
