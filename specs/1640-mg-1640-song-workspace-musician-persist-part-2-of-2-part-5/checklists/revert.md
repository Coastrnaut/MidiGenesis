# Revert Requirements Quality Checklist: MG-1640

**Purpose**: Unit tests for the requirements of reverting one older version
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is "an edit" defined as a concrete stored unit? [Clarity, Spec §Input] — Met: Input: one stored version of a workspace song.
- [x] CHK002 - Is "overlap" defined so that a reader can decide it for any pair of changes? [Clarity, Spec §FR-004, Assumptions] — Met: FR-004 (a later change touched the same note or setting, or same-pitch overlap) and Assumptions (MG-1576 rule).
- [x] CHK003 - Are the song parts that can and cannot be reverted listed? [Completeness, Spec §FR-005, Clarifications] — Met: FR-005 plus clarification 3 (track add/remove) and Story 2 scenario 2.
- [x] CHK004 - Is the stored result (kind, author, label) specified? [Completeness, Spec §FR-003, Clarifications] — Met: FR-003 and clarification 2: one manual edit by the person, "Revert version N".

## Consistency and Coverage

- [x] CHK005 - Do the refusal codes in the requirements, edge cases and user stories agree? [Consistency, Spec §FR-004..FR-006, Edge Cases] — Met: FR-004..FR-006 codes; Story 2 and Edge Cases describe the same refusals.
- [x] CHK006 - Are lock kinds and the song kinds they cover named? [Coverage, Spec §FR-006, Edge Cases, Plan §Constitution Check] — Met: FR-006 (locks and region locks) and Edge Cases (classic songs keep MG-1576; region locks refused).
- [x] CHK007 - Is the stale-read case specified? [Coverage, Spec §Story 2 scenario 4, FR-006] — Met: Story 2 scenario 4 and FR-006 (ws.service.stale).
- [x] CHK008 - Is the agent-caller case specified? [Coverage, Clarifications, FR-006] — Met: Clarification 4 and FR-006 (ws.service.not_permitted).

## Acceptance and Replay

- [x] CHK009 - Are SC-001..SC-004 countable from a planted song? [Measurability, Spec §Success Criteria] — Met: SC-001..SC-004 are track equality, version counts and hashes on a planted song.
- [x] CHK010 - Is it stated that stored versions are never edited and replay unchanged? [Coverage, Spec §FR-007, Edge Cases, SC-004] — Met: FR-007, Edge Cases (replay) and SC-004.

## Notes

- Items are judged one by one; each ticked item names the section that meets it.
