# Refusal Requirements Quality Checklist: unmeasured v4 gates refuse

**Purpose**: Unit tests for the requirements of the not-measured refusal
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the item satisfied (reviewed in the autonomous run at the lead's request;
fixed: FR numbering order).

## Requirement Completeness

- [x] CHK001 - Is the unmeasured condition defined for every gate that can be unmeasured today (hook, range, parse, gate_term, fault_rise)? [Completeness, Spec §User Story 2]
- [x] CHK002 - Is the behaviour for a gate with no row at all specified? [Completeness, Spec §FR-001, §Assumptions]
- [x] CHK003 - Are the readers that must stay unchanged (score, v1 side, editGates) named? [Completeness, Spec §FR-003]
- [x] CHK004 - Is the exit code of a refused check specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 - Is the exact refusal text (`<gate>_not_measured`) and where it appears (status, detail, reasons) specified? [Clarity, Spec §FR-001]
- [x] CHK006 - Is "cannot measure" for gate_term defined, including values unknown in both songs? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 - Is FR-002 consistent with MG-3718's earlier hook text (replaced, not duplicated)? [Consistency, Spec §FR-002]
- [x] CHK008 - Do codes and schema ids stay consistent with the existing contracts? [Consistency, Spec §FR-004]
- [x] CHK009 - Is the edge case "moved term wins" consistent with FR-001? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK010 - Do AC-1..AC-3 each map to a measurable outcome (SC-001, SC-002)? [Measurability, Spec §SC]
- [x] CHK011 - Is the corpus impact (rows refused per reason) required to be reported? [Measurability, Spec §SC-003]

- [x] CHK013 - Is the line between an unconfigured gate and an unmeasured one defined, with the status for each? [Clarity, Spec §FR-001, §User Story 2]

## Dependencies and Assumptions

- [x] CHK012 - Is the §9 corpus's missing hook trace stated with how the harness treats it? [Assumption, Spec §Assumptions]
