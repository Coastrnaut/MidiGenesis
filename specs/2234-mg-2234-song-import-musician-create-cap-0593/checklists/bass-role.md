# Bass role checklist: requirements quality

**Purpose**: Check that the rule can be applied by hand with one result
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Requirements quality

- [X] CHK001 Is "low" defined by a number and a way to find the middle? [Clarity, Spec FR-002]
- [X] CHK002 Is "one voice" defined for played notes that overlap a little? [Clarity, Spec FR-002]
- [X] CHK003 Is it stated which track wins when several qualify? [Coverage, Spec Edge Cases]
- [X] CHK004 Is it stated what must not change? [Completeness, Spec FR-004]
- [X] CHK005 Are the places where the rule applies and does not apply named? [Completeness, Spec FR-006, Assumptions]
- [X] CHK006 Is the person told? [Completeness, Spec FR-005]

## Review 2026-12-12

Each item was read against spec.md, plan.md and the contracts where there are any.

- CHK001: Met: middle pitch, lower of two, below note 48
- CHK002: Met: up to an eighth of a quarter note
- CHK003: Met: the lowest middle pitch
- CHK004: Met: notes, program, channel, controllers; a name from the file
- CHK005: Met: four places, and the plain reader of the scoring tools
- CHK006: Met: one reported line with its code

## Second review 2026-12-13

All items unticked in thought and read again against the spec, then the code and the tests, with both amendments.

- CHK001, CHK002, CHK004, CHK006: Met; each number has a test on both sides.
- CHK003: Not met for two tracks with the same middle pitch; W-005 of amendment 002 closes it. The code already took the first.
- CHK005: Not met after the lane commands were added, and amendment 001 named `adherence` wrongly; W-003 and W-004 close it.
