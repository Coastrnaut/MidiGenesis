# Revert Requirements Quality Checklist: MG-1640

**Purpose**: Unit tests for the requirements of reverting one older version
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is "an edit" defined as a concrete stored unit? [Clarity, Spec §Input]
- [ ] CHK002 - Is "overlap" defined so that a reader can decide it for any pair of changes? [Clarity, Spec §FR-004, Assumptions]
- [ ] CHK003 - Are the song parts that can and cannot be reverted listed? [Completeness, Spec §FR-005, Clarifications]
- [ ] CHK004 - Is the stored result (kind, author, label) specified? [Completeness, Spec §FR-003, Clarifications]

## Consistency and Coverage

- [ ] CHK005 - Do the refusal codes in the requirements, edge cases and user stories agree? [Consistency, Spec §FR-004..FR-006, Edge Cases]
- [ ] CHK006 - Are lock kinds and the song kinds they cover named? [Coverage, Spec §FR-006, Edge Cases, Plan §Constitution Check]
- [ ] CHK007 - Is the stale-read case specified? [Coverage, Spec §Story 2 scenario 4, FR-006]
- [ ] CHK008 - Is the agent-caller case specified? [Coverage, Clarifications, FR-006]

## Acceptance and Replay

- [ ] CHK009 - Are SC-001..SC-004 countable from a planted song? [Measurability, Spec §Success Criteria]
- [ ] CHK010 - Is it stated that stored versions are never edited and replay unchanged? [Coverage, Spec §FR-007, Edge Cases, SC-004]

## Notes

- Items are judged one by one; each ticked item names the section that meets it.
