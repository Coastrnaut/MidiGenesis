# Separate numbers checklist: Bench reports render tail, preemption and per-fixture latency

**Purpose**: Review whether the requirements keep the numbers apart and say what each is
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer found the requirement well written; it does not mean the work is done.

## Clarity

- [x] CHK001 Is the tail defined with its level and its start? [Clarity, Spec Background, FR-001, Assumptions]
- [x] CHK002 Are both preemption times defined from the same moment? [Clarity, Spec FR-002]
- [x] CHK003 Are edit latency and export latency defined by what they hold? [Clarity, Spec Background]
- [x] CHK004 Is the set of fixtures defined? [Clarity, Spec Clarifications, SC-003]

## Completeness

- [x] CHK005 Is it specified what happens when a render has already finished at the claim? [Edge Case, Spec FR-004, Edge Cases]
- [x] CHK006 Is a failed number kept apart from a zero? [Completeness, Spec Edge Cases]
- [x] CHK007 Is the effect on the existing report and choice stated? [Consistency, Spec FR-007, FR-009]

## Honesty

- [x] CHK008 Are combined numbers forbidden in words that a test can check? [Measurability, Spec FR-003, FR-006, SC-004]
- [x] CHK009 Is it stated that no time is judged and no run is chosen? [Consistency, Spec FR-008]
- [x] CHK010 Is it stated what the preemption time leaves out? [Completeness, Spec FR-010]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
- Reviewed 2026-12-21 against spec, plan and contracts/report.md: 10 of 10 met.
