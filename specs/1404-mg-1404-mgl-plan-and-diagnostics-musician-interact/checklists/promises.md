# Bar level, promise and scale checklist: requirements quality

**Purpose**: Check that the three parts can be decided from the text alone
**Created**: 2026-12-13
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Requirements quality

- [X] CHK001 Are range and neutral value of intensity and polyphony given? [Clarity, Spec FR-001]
- [X] CHK002 Is it defined which notes a bar level may change, and how held, exact and locked notes count? [Completeness, Spec FR-002, Edge Cases]
- [X] CHK003 Is it defined which note gives way when there are too many? [Clarity, Spec FR-003]
- [X] CHK004 Is the order with ENERGY and the velocity curve clear? [Conflict, Spec Clarifications]
- [X] CHK005 Is the leap defined for chords and over rests? [Edge Case, Spec Edge Cases]
- [X] CHK006 Is the report of a broken promise defined: text, bar, number, and that notes stay? [Completeness, Spec FR-004, Edge Cases]
- [X] CHK007 Is it clear what follows the scale and what follows the key, also after a key change? [Clarity, Spec FR-005, Edge Cases]
- [X] CHK008 Are wrong statements covered with their outcome? [Coverage, Spec Edge Cases]
- [X] CHK009 Can the success be measured, including that good notes are not reported? [Measurability, Spec SC-001, SC-002]
- [X] CHK010 Are old plans protected, and is every word kept when a plan is written again? [Consistency, Spec FR-006, FR-007, SC-003]

## Review 2026-12-13

- CHK001: Met
- CHK002: Met since the second clarify pass
- CHK003: Met: the highest and lowest stay longest
- CHK004: Met since the second clarify pass: the bar counts last
- CHK005: Met: highest notes, rests do not matter
- CHK006: Met: the first 20, then the total
- CHK007: Met since the second clarify pass
- CHK008: Met
- CHK009: Met
- CHK010: Met
