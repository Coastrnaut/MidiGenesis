# Lifecycle Requirements Quality Checklist: MG-3629

**Purpose**: Requirements quality for the experiment controller (reviewer evaluation requested in the lead brief)
**Created**: 2026-12-16
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met, not that the work is implemented.

## Determinism and recovery

- [x] CHK001 Is serial and parallel equivalence stated with a measurable criterion? [Clarity, Spec FR-5, SC-1]
- [x] CHK002 Is resume defined so that completed, pending and credited steps are each handled explicitly? [Completeness, Spec FR-6]
- [x] CHK003 Is "no double credit" measurable at every step boundary? [Measurability, Spec SC-2]
- [x] CHK004 Is "last good pointer" defined? [Clarity, Spec Definitions]

## Safety and refusals

- [x] CHK005 Are offline, no-provider, no-DAW and no-automatic-resend rules stated? [Completeness, Spec FR-9]
- [x] CHK006 Are refusal causes listed for a missing guard, stale source, lost metric and exact tie? [Coverage, Spec SC-5, Edge cases]
- [x] CHK007 Is the boundary between proposing a candidate and crediting it unambiguous? [Consistency, Spec FR-7, Definitions]

## Rotation and limits

- [x] CHK008 Is "material new evidence" for 9A defined, including what does not reset the allowance? [Clarity, Spec Definitions, Scenario 3]
- [x] CHK009 Are worker, memory and wall-clock limits each given an observable outcome? [Measurability, Spec SC-4]
- [x] CHK010 Are dependencies on MG-3605, MG-3626, MG-3627, MG-3628 and MG-3609 and the out-of-scope items documented? [Dependencies, Spec Assumptions]
