# Scale checklist: requirements quality

**Purpose**: Check that growth, sameness and limits are stated so that they can be judged
**Created**: 2026-12-13
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Requirements quality

- [X] CHK001 Are all kinds of events named for which the growth is required? [Completeness, Spec FR-001]
- [X] CHK002 Is "never hangs" given as a number? [Measurability, Spec SC-001]
- [X] CHK003 Is it clear for which files the song must be the same? [Clarity, Spec FR-002]
- [X] CHK004 Is the result of several changes at one place stated? [Edge Case, Spec US2]
- [X] CHK005 Is the limit of the bar number a number? [Clarity, Spec FR-003]
- [X] CHK006 Is stated what happens when one of many changes is invalid? [Exception, Spec FR-004]
- [X] CHK007 Is the border to the rest of the program stated? [Scope, Spec Assumptions]

## Review 2026-12-13

Each item was read against spec.md and plan.md.

- CHK001: Met: seven kinds. CHK002: Met: 120 seconds for one million of each kind. CHK003: Met: last bar at most 2,000,000,000
- CHK004: Met: the last one counts. CHK005: Met. CHK006: Met: nothing is changed. CHK007: Met: only the conversion

## Second review 2026-12-13

All items were unticked and read again, this time against the code in src/core/time.cpp and src/midi/smf.cpp as well.

- [X] CHK008 Does the measured number cover every kind of event that the requirement names? [Consistency, Spec FR-001, SC-001]
- [X] CHK009 Is it stated from which number bars are counted? [Clarity, Spec FR-003]

Found: CHK002 and CHK008 were not met, because SC-001 did not say that notes are among the kinds; CHK009 was open. Both are in the spec now.
