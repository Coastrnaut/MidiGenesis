# Lenient mode checklist: requirements quality

**Purpose**: Check that each kind of damage has one defined outcome
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Requirements quality

- [X] CHK001 Are the kinds of damage listed? [Completeness, Spec FR-002]
- [X] CHK002 Is it defined where a track with a wrong length ends? [Clarity, Spec Clarifications]
- [X] CHK003 Is the count defined for each loss? [Measurability, Spec FR-004]
- [X] CHK004 Is it stated that limits are not weakened? [Consistency, Spec FR-005, Edge Cases]
- [X] CHK005 Is the default mode protected? [Consistency, Spec FR-001, SC-003]
- [X] CHK006 Is the outcome of cancelling defined? [Coverage, Spec FR-007]
- [X] CHK007 Are the cases that stay refused named? [Coverage, Spec Edge Cases]

## Review 2026-12-12

Each item was read against spec.md, plan.md and the contracts where there are any.

- CHK001: Met: six kinds
- CHK002: Met: end mark or next track header
- CHK003: Met: notes, bytes, tracks, or 1
- CHK004: Met, also for tracks found again
- CHK005: Met: refused exactly as before
- CHK006: Met: nothing changes
- CHK007: Met: not MIDI, format 2, time division, no channel event, limits

## Second review 2026-12-13

All items unticked in thought and read again against the spec with amendment 001, then the code and both tests.

- CHK001, CHK002, CHK003: Met; each kind of damage and each code of the data model has a case in the test with its count.
- CHK004: Met with W-002: a message that is really over the limit stays refused, a broken length is damage.
- CHK005: Met; the strict reader shares only the event loop, and the rescue switch is off there.
- CHK006, CHK007: Met; the Studio test holds Cancel, agreement and a file with nothing to read.
