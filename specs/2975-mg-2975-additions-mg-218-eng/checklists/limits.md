# Limits checklist: The coordinator holds its windows, refusals and limits

**Purpose**: Review whether windows, refusals, limits and the stop are pinned down
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer found the requirement well written; it does not mean the work is done.

## Clarity

- [x] CHK001 Is "window" defined by track and section? [Clarity, Spec Background]
- [x] CHK002 Is it stated what counts as touching a window? [Clarity, Spec Clarifications]
- [x] CHK003 Are the three kinds of unusable proposal told apart by their reason? [Clarity, Spec FR-002]
- [x] CHK004 Is the moment at which a stop takes effect fixed? [Clarity, Spec FR-005, Clarifications]

## Consistency and coverage

- [x] CHK005 Is the exception for tool conversations stated where the calls per role are limited? [Consistency, Spec FR-003, Edge Cases]
- [x] CHK006 Are the limit values 0, 1 and more than 1 covered? [Coverage, Spec US3 scenario 1]
- [x] CHK007 Is the case of a missing track covered? [Edge cases, Spec Edge Cases]
- [x] CHK008 Is the change to offline work announced, not silent? [Completeness, Spec FR-004]

## Honesty

- [x] CHK009 Is each rule paired with a planted fault? [Measurability, Spec FR-006, SC-005]
- [x] CHK010 Is it stated that the behaviour exists already and what may change? [Scope, Spec Assumptions]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
- Reviewed 2026-12-21 against spec, plan and contracts/session-limits.md: 10 of 10 met.
