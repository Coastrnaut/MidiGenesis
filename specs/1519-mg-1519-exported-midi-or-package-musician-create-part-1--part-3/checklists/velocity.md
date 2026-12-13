# Velocity curve checklist: requirements quality

**Purpose**: Check that the curve can be measured and that accents and the person's own notes are safe
**Created**: 2026-12-13
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Requirements quality

- [X] CHK001 Is it defined what is measured in a bar, and with which tolerance? [Measurability, Spec FR-002, SC-001]
- [X] CHK002 Is the value of each bar defined, also for a section of one bar? [Clarity, Spec US1, Edge Cases]
- [X] CHK003 Is "accents stay" stated so that it can be decided? [Clarity, Spec FR-003]
- [X] CHK004 Is the outcome defined when accents do not fit into 1 to 127? [Edge Case, Spec Edge Cases]
- [X] CHK005 Are the person's exact notes and locked notes protected, and is their part in the mean clear? [Consistency, Spec FR-002, FR-005]
- [X] CHK006 Is the order with ENERGY, TENSION and later settings clear? [Conflict, Spec Clarifications, Edge Cases, Assumptions]
- [X] CHK007 Are wrong and half-stated values covered? [Coverage, Spec Edge Cases]
- [X] CHK008 Are notes before the section's first bar covered? [Edge Case, Spec Edge Cases]
- [X] CHK009 Are old plans protected, and both written forms covered? [Consistency, Spec FR-006, FR-007, SC-002]

## Review 2026-12-13

- CHK001: Met: the mean of the notes that may change, one step
- CHK002: Met: a straight line from the first to the last bar; one bar has the start value
- CHK003: Met: a louder note never becomes softer than the other
- CHK004: Met: the distances are made smaller, the mean stays
- CHK005: Met since the second clarify pass
- CHK006: Met
- CHK007: Was not met for an end value alone; added
- CHK008: Was not met; added
- CHK009: Met
