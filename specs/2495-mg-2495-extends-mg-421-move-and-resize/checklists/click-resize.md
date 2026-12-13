# Click resize requirements

**Purpose**: Check that result, button states, refusals and size are fully specified
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Requirements quality

- [X] CHK001 Are edge, direction and amount defined for every button? [Completeness, Spec FR-001]
- [X] CHK002 Is "the same result as a drag" measurable? [Clarity, Spec US1 scenario 2, SC-002]
- [X] CHK003 Are the states without a selection and with the other roll in front defined? [Coverage, Spec FR-004]
- [X] CHK004 Are refusals defined for locks and for lengths that are too short? [Coverage, Spec FR-005, Edge Cases]
- [X] CHK005 Is the number of history steps fixed for changed, refused and ineffective clicks? [Measurability, Spec SC-003]
- [X] CHK006 Are the three ways to cancel a drag named? [Completeness, Spec US2, SC-004]
- [X] CHK007 Are names and keyboard reach of the buttons required? [Coverage, Spec FR-006]
- [X] CHK008 Is the size limit of the window a number? [Clarity, Spec FR-007]
- [X] CHK009 Is the detached window addressed? [Gap]
- [X] CHK010 Does the requirement on shortcuts agree with the one on keyboard reach? [Consistency, Spec FR-006, FR-008]

## Review 2026-12-12

Each item was read against spec.md, plan.md and the contracts where there are any.

- CHK001: Met: four buttons, one grid step, one beat without snapping.
- CHK002: Met: start, length, pitch, note number and history steps.
- CHK003: Met: unavailable, and hidden.
- CHK004: Met.
- CHK005: Met: 1, 0 and 0.
- CHK006: Met: Escape, loss of focus, change of tool.
- CHK007: Met.
- CHK008: Met: 1280x720 and no added height.
- CHK009: Met: excluded in Assumptions, its keyboard resize stays.
- CHK010: Met: Tab only, no new shortcut.
