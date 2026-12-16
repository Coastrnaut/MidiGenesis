# Stale item requirements

**Purpose**: Check that identity, change and allowed results are fully specified
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Requirements quality

- [X] CHK001 Is the allowed result defined for items of notes in view and out of view? [Completeness, Spec FR-002]
- [X] CHK002 Is "the same note" defined in terms that can be compared? [Clarity, Spec FR-002]
- [X] CHK003 Is "large zoom" a number? [Clarity, Spec Assumptions]
- [X] CHK004 Are all kinds of view change named? [Coverage, Spec FR-001, SC-001]
- [X] CHK005 Is the note with the cursor covered, which may keep an item out of view? [Coverage, Spec FR-004, US1 scenario 4]
- [X] CHK006 Is it stated why counting items is not enough? [Consistency, Spec Edge Cases]
- [X] CHK007 Is the case of a fault in the program covered? [Gap, Spec FR-005]

## Review 2026-12-12

Each item was read against spec.md, plan.md and the contracts where there are any.

- CHK001: Met: the same note; nothing only for a note out of view.
- CHK002: Met: pitch, position, length, track.
- CHK003: Met: at least 8 times.
- CHK004: Met: zoom, time scroll, pitch scroll.
- CHK005: Met.
- CHK006: Met.
- CHK007: Met: the program changes only if the test shows a fault when it is run.

## Second review 2026-12-13

All items were unticked and read again, with tests/gui/test_layered_roll_accessibility.cpp and src/gui/pianoroll_accessible.cpp at hand. CHK001 to
CHK007 are met by the spec.

- [x] CHK008 Do the scenarios and the clarifications agree about an item that comes back? [Conflict, Spec US1 scenario 2, amendment 001]

Found: scenario 2 was stricter than the clarification; amendment 001 settles it.
