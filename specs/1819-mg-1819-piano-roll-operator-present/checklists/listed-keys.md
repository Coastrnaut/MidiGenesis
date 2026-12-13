# Listed keys requirements checklist

**Purpose**: Review of the requirements for listing the fixed piano roll keys
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Requirements quality

- [X] CHK001 Are the three keys and their exact action names specified? [Completeness, Spec scenario 1, FR-001]
- [X] CHK002 Is the scope text of a fixed row defined? [Clarity, FR-006]
- [X] CHK003 Is the behaviour of Assign, Clear and Reset all on fixed rows specified? [Coverage, FR-002, Edge Cases]
- [X] CHK004 Are the dialog, the reference and the document required to agree? [Consistency, FR-003]
- [X] CHK005 Is the placement of the new rows defined? [Clarity, Edge Cases]
- [X] CHK006 Is the failure condition of the test stated? [Measurability, FR-005]
- [X] CHK007 Is the scope boundary to other missing roll keys stated? [Scope, Assumptions]
- [X] CHK008 Is the key handling itself kept unchanged? [Consistency, FR-004]

## Review 2026-12-12

Each item was read against spec.md, plan.md and the contracts where there are any.

- CHK001: Met: K, J and Ctrl+Shift+D with three named actions.
- CHK002: Met: "Piano roll (fixed key)" and "Focus (fixed key)".
- CHK003: Met: nothing changes, the status line says the keys are fixed; Reset all leaves them.
- CHK004: Met: same three rows in all three.
- CHK005: Met: after the changeable commands.
- CHK006: Met: a missing row fails the test.
- CHK007: Met: F, G, Ctrl+L, Ctrl+Shift+L are an open point.
- CHK008: Met.
