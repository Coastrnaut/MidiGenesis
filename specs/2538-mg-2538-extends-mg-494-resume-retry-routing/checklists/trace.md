# Trace checklist: See what an interrupted run left

**Purpose**: Review whether "interrupted", "duplicate", "unknown" and "recovered" are pinned down
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer found the requirement well written; it does not mean the work is done.

## Clarity

- [x] CHK001 Is it stated when a session counts as interrupted? [Clarity, Spec FR-001, Assumptions]
- [x] CHK002 Is an unfinished draft defined? [Clarity, Spec FR-002]
- [x] CHK003 Are all labels of a step separate fields? [Clarity, Spec FR-003]
- [x] CHK004 Is a duplicate defined so that an unsent request cannot be one? [Clarity, Spec FR-004, Edge Cases]
- [x] CHK005 Is the place to go on defined for several unfinished steps? [Clarity, Spec FR-005]

## Coverage

- [x] CHK006 Are a running session, a closed one and an interrupted one covered? [Coverage, Spec US1]
- [x] CHK007 Is it stated that a finished loop is not recovery? [Coverage, Spec FR-006]
- [x] CHK008 Is the existing behaviour named that only gets a check? [Coverage, Spec FR-009]

## Safety and privacy

- [x] CHK009 Is "nothing sent, written or decided" required? [Safety, Spec FR-007]
- [x] CHK010 Is it stated that request and answer text is not shown? [Privacy, Spec FR-007]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
- Reviewed 2026-12-21 against spec, plan and contracts/run-trace.md: 10 of 10 met.
