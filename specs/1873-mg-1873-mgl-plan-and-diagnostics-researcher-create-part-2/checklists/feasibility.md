# Feasibility Check Requirements Checklist: Base plan feasibility check (MG-1873)

**Purpose**: Review the requirements quality of the base feasibility check before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is the fixed check seed stated as one value, and is it stated that the brief's seed is never used? [Completeness, Spec §FR-001]
- [x] CHK002 Are all six checks named, with no check beyond the acceptance's list? [Completeness, Spec §FR-002]
- [x] CHK003 Is each check paired with exactly one result code? [Completeness, Spec §US1]
- [x] CHK004 Is the output document's full field list specified? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK005 Is "scope bar" defined, including inclusive bounds and how a note is placed in a bar? [Clarity, Spec §Clarifications]
- [x] CHK006 Are the thresholds stated as numbers with their comparison (at least 8, at least 16)? [Clarity, Spec §FR-002]
- [x] CHK007 Is "locked note" defined (notes of the lock tracks)? [Clarity, Spec §FR-002]
- [x] CHK008 Is "each by-construction check fails" defined as a planted edit that the comparison must detect, with the vacuous outcome named? [Clarity, Spec §US1-6]

## Requirement Consistency

- [x] CHK009 Is the split between refusals (malformed brief, exit 7) and result codes (feasible false, exit 0) consistent across spec, clarifications and contract? [Consistency, Spec §Edge Cases]
- [x] CHK010 Is compile failure consistently the only code when present? [Consistency, Spec §FR-004]
- [x] CHK011 Does "final inclusion still runs at the brief seed" agree with leaving the kit's run path unchanged? [Consistency, Spec §FR-006]

## Scenario and Edge Case Coverage

- [x] CHK012 Are unknown lock or scope tracks and out-of-range bars covered? [Coverage, Spec §Edge Cases]
- [x] CHK013 Is a brief without a scoped object or base plan covered? [Coverage, Spec §Edge Cases]
- [x] CHK014 Is seed independence stated as a measurable outcome? [Measurability, Spec §SC-003]

## Non-Functional

- [x] CHK015 Is it stated that no note, pitch, bar content or plan text appears in any output? [Privacy, Spec §FR-003, §SC-002]
- [x] CHK016 Are offline, no send and no write stated? [Security, Spec §FR-005]

## Notes

- `/speckit-implement` reads checklist state; it does not change the markers.
