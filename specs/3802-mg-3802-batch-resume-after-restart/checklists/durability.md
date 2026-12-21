# Durability, Spending and Privacy Checklist: Resume a submitted batch after a restart

**Purpose**: Check that the requirements about kept records, money and private content are complete and clear
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written. It does not mean that the code is done.

## Durability

- [x] CHK001 - Is it stated at which moments a record is written? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the result of a crash during a write defined? [Coverage, Spec §FR-009]
- [x] CHK003 - Is each state a record can be found in at opening given a behaviour? [Completeness, Spec §FR-004, FR-006, FR-007]
- [x] CHK004 - Is it defined what happens to a record that cannot be read, and to new offers meanwhile? [Edge Case, Spec §FR-008]
- [x] CHK005 - Is the behaviour of a read-only song defined for showing, sending and marking? [Coverage, Edge Cases]
- [x] CHK006 - Is it clear which song folder a record belongs to after another song was opened? [Clarity, Spec §FR-010]

## Spending

- [x] CHK007 - Is it stated that opening never sends, for every state? [Clarity, Spec §FR-003, FR-006]
- [x] CHK008 - Is it defined which amounts count after the restart when prices changed? [Clarity, US1 scenario 2, SC-003]
- [x] CHK009 - Is it consistent that a saved record counts once and an uncertain one not again? [Consistency, Spec §FR-006, FR-007]
- [x] CHK010 - Is counting the same batch twice excluded for a song opened twice and for a copied song? [Coverage, Spec §FR-010, FR-011]
- [x] CHK011 - Is there a defined way out when the provider no longer has an open batch, so that it does not count for ever? [Gap, Spec §FR-012]

## Privacy

- [x] CHK012 - Is the content of a record listed completely, with what it must not hold? [Completeness, Spec §FR-002]
- [x] CHK013 - Is it stated whether records leave the computer with archives and backups? [Coverage, Spec §FR-011]
- [x] CHK014 - Is the check of an answer without its request text defined, tool calls included? [Clarity, Spec §FR-005]

## Measurability

- [x] CHK015 - Can each success criterion be counted or compared without judgement? [Measurability, Spec §SC-001 to SC-005]
- [x] CHK016 - Is it stated what the tests cannot show about the real provider? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these marks and does not change them.
- Reviewed on 2026-12-21. CHK011 was not met at first: an open batch the provider no longer has would have counted for ever.
  FR-012 was added for it. All other items held.
