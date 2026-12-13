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
