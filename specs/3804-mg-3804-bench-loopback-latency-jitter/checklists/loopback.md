# Loopback measurement checklist: Bench reports round-trip loopback latency

**Purpose**: Review whether the requirements keep a missing device, a stand-in and a measurement apart
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer found the requirement well written; it does not mean the work is done.

## Clarity

- [x] CHK001 Are the start and the end of the round trip defined? [Clarity, Spec Background, FR-001]
- [x] CHK002 Is jitter defined by named figures apart from latency? [Clarity, Spec FR-002]
- [x] CHK003 Is the content of the device path listed? [Clarity, Spec FR-003]

## Completeness

- [x] CHK004 Is every way of having no measurement covered: no name, missing device, no note back, device lost? [Coverage, Spec Edge Cases, FR-004]
- [x] CHK005 Is the handling of lost notes specified, with the waiting time? [Completeness, Spec FR-007, Clarifications]
- [x] CHK006 Is it stated which device kinds are not measured? [Completeness, Spec FR-008]

## Honesty and safety

- [x] CHK007 Can a stand-in never be read as a measurement by the wording? [Consistency, Spec FR-005]
- [x] CHK008 Is opening a device limited to the operator's explicit choice? [Safety, Spec FR-006]
- [x] CHK009 Is the acceptance exact and independent of the machine's load? [Measurability, Spec SC-001, FR-009]
- [x] CHK010 Are both planted faults of the ledger covered by a criterion? [Traceability, Spec SC-003]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
- Reviewed 2026-12-21 against spec, plan and contracts/report.md: 10 of 10 met.
