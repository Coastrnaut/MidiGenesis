# Diagnostics Checklist: Minimal conflict set (MG-2239, AC-1)

**Purpose**: Requirements-quality review of the conflict diagnostics and compatibility requirements
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text satisfactory; it does not mean the work is done.

## Correctness

- [x] CHK001 - Are the four musician constraints named exactly, with their order? [Clarity, Spec §FR-001]
- [x] CHK002 - Is the loosest form of each constraint defined with values? [Clarity, Spec §FR-002]
- [x] CHK003 - Are both minimality and the conflict property stated as checkable rules? [Measurability, Spec §FR-003]
- [x] CHK004 - Is it required that the set rests on an exact feasibility answer, not the beam search? [Completeness, Spec §FR-002]
- [x] CHK005 - Is the case "beam search refuses, a melody exists" defined so no false conflict is named? [Edge Case, Spec §Edge Cases]
- [x] CHK006 - Is the case "impossible with every constraint loosened" defined? [Edge Case, Spec §Edge Cases]
- [x] CHK007 - Is the planted every-constraint reporter defined as a fault the test must catch? [Coverage, Spec §US1 scenario 5]

## Compatibility

- [x] CHK008 - Is it stated which route reports the set and which routes keep their refusals? [Consistency, Spec §Clarifications, §FR-004]
- [x] CHK009 - Is the refusal's exact text format specified, with the error code unchanged? [Clarity, Spec §FR-004, contract]
- [x] CHK010 - Is byte-identity of successful results and other refusals required? [Completeness, Spec §FR-005]
- [x] CHK011 - Are the split-off ACs (AC-3, AC-4) named with the reason they are out of scope? [Scope, Spec §Scope]

## Notes

- `/speckit-implement` reads these markers and never changes them.
