# Latency measurement checklist: Bench measures input to shown frame directly

**Purpose**: Review whether the requirements say exactly what is measured, stay honest, and hold on a busy machine
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer found the requirement well written; it does not mean the work is done.

## Clarity

- [ ] CHK001 Are the start and the end of input to frame defined, with and without a screen? [Clarity, Spec Background, FR-008]
- [ ] CHK002 Is it stated that the number is measured and never derived from paint? [Clarity, Spec FR-001]
- [ ] CHK003 Is "during a render" defined so that an ended render cannot count? [Clarity, Spec FR-002, FR-006]
- [ ] CHK004 Is the spread of the drag delay defined by named figures? [Clarity, Spec FR-004]

## Completeness

- [ ] CHK005 Are both inputs specified for all three conditions? [Completeness, Spec FR-002, SC-001]
- [ ] CHK006 Is it specified what is left out of the number? [Completeness, Spec FR-008, Assumptions]
- [ ] CHK007 Is audio start kept apart and its missing device latency stated? [Completeness, Spec FR-005]

## Honesty and robustness

- [ ] CHK008 Is the handling of a missed target specified without retry or choice of runs? [Consistency, Spec FR-006, FR-007]
- [ ] CHK009 Does the acceptance hold on any machine load? [Measurability, Spec FR-010, SC-002]
- [ ] CHK010 Is the case of an input without a frame specified? [Edge Case, Spec Edge Cases]
- [ ] CHK011 Is the planted fault of the ledger covered by a criterion? [Traceability, Spec SC-003]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
