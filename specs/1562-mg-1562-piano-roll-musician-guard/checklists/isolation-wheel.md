# Isolation and wheel requirements checklist

**Purpose**: Review of the requirements for isolation and the wheel rule
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Requirements quality

- [X] CHK001 Is leftover scroll movement defined in measurable terms? [Clarity, FR-001]
- [X] CHK002 Is it defined when a zoom must still work? [Coverage, US1 scenario 2]
- [X] CHK003 Is a device without event times covered? [Edge Case]
- [X] CHK004 Is it stated which tracks and which bars are kept? [Clarity, US2, FR-005]
- [X] CHK005 Is "exactly as before" measurable? [Measurability, FR-003, SC-002]
- [X] CHK006 Is the order of what Escape does defined? [Consistency, Clarifications, US2 scenario 3]
- [X] CHK007 Is it defined what happens to notes edited out of sight? [Edge Case, FR-006]
- [X] CHK008 Are the ways in which an isolation ends by itself listed? [Completeness, Edge Cases]
- [X] CHK009 Can the isolation be used without a keyboard and noticed without seeing colour? [Accessibility, FR-002, FR-007]
- [X] CHK010 Is "greyscale" defined although there is no such mode? [Assumption, FR-010]
- [X] CHK011 Is the edit of the lock check named? [Clarity, FR-011]

## Review 2026-12-12

Each item was read against spec.md, plan.md and the contracts where there are any.

- CHK001: Met: gesture phase or a rest of more than 150 ms.
- CHK002: Met: after the rest or with a new gesture.
- CHK003: Met: every event counts as new.
- CHK004: Met: the active track and tracks of selected notes; bars in which selected notes sound.
- CHK005: Met: visibility of each track, selection and song are compared.
- CHK006: Met: gesture, isolation, selection.
- CHK007: Met: refused with code and reason.
- CHK008: Met: other active track, mode change, last track gone, other song.
- CHK009: Met: pointer menu; words in drawing, description and control.
- CHK010: Met: drawn colours converted to grey, at least 8 of 255 steps.
- CHK011: Met: "Regenerate selection".

## Second review 2026-12-13

All items unticked in thought and read again against the spec, then the code and the tests.

- CHK001 to CHK003: Met; the wheel test holds phases, 150 and 151 ms, and events without time.
- CHK004 to CHK007, CHK009 to CHK011: Met; each has a check in the five tests.
- CHK008: Met in the spec, but "another song is opened" did not say which ways count, and the code covered one of six. Amendment 001.
