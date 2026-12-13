# Scale step checklist: requirements quality

**Purpose**: Check that the new move is musically clear and leaves old plans alone
**Created**: 2026-12-13
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Requirements quality

- [X] CHK001 Is the scale that the steps count in defined, also without a key and after a key change? [Clarity, Spec Edge Cases, Assumptions]
- [X] CHK002 Is the range of the number given, with the outcome of 0 and of a value outside it? [Completeness, Spec FR-001]
- [X] CHK003 Is the outcome defined for notes that are outside the scale before the move? [Edge Case, Spec Clarifications]
- [X] CHK004 Is it defined what a step is in a scale that has not seven notes? [Edge Case, Spec Edge Cases]
- [X] CHK005 Is it clear when the warning comes, where it stands, how often, and what it names? [Clarity, Spec FR-003, Clarifications]
- [X] CHK006 Can "leaves the key" be decided without listening? [Measurability, Spec FR-003]
- [X] CHK007 Are old plans protected with a measurable outcome? [Consistency, Spec FR-004, SC-002]
- [X] CHK008 Are both written forms of a plan covered? [Coverage, Spec FR-005]
- [X] CHK009 Is it stated what is left out? [Completeness, Spec Assumptions]

## Review 2026-12-13

- CHK001: Met: the start key, C major without a key
- CHK002: Met: -127 to 127, 0 changes nothing, others refused
- CHK003: Met: it keeps its distance to the scale note below
- CHK004: Was not met; the spec now says it
- CHK005: Met: once, at the statement with the move, at most eight notes
- CHK006: Met: outside all keys of the plan
- CHK007: Met: same notes and hash; an old plan can get the new warning, which changes neither
- CHK008: Met
- CHK009: Met: engine tracks, repairs
