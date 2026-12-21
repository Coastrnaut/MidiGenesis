# Journey and Refusal Checklist: Compile and gate a chord-following lead

**Purpose**: quality of the requirements for the journey and its refusals
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means that the reviewer found the requirement well written; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 Are the engines in scope defined by a rule, not by a sample? [Completeness, Spec §Clarifications, §FR-001]
- [x] CHK002 Is every refusal of the journey listed with what the answer must name? [Completeness, Spec §FR-004, contract]

## Requirement Clarity

- [x] CHK003 Are "strong beat" and "chord tone" defined so that the share can be counted? [Clarity, Spec §SC-002]
- [x] CHK004 Is it clear which candidates the gate takes and which it does not? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK005 Do the permission rules agree between the stories, FR-004 and the contract (writing needs it, gating does not)? [Consistency]
- [x] CHK006 Do "no product change" and "a change only if a fault is found" agree? [Consistency, Spec §FR-006, §Assumptions]

## Acceptance Criteria Quality

- [x] CHK007 Does each success criterion have a number, and is a planted fault named? [Measurability, Spec §SC-001..SC-004]

## Scenario Coverage

- [x] CHK008 Are a passing gate and a failing gate both required? [Coverage, Spec §FR-003]
- [x] CHK009 Is it required that the person's song and files stay unchanged? [Coverage, Spec §FR-005]

## Notes

Reviewed 2026-12-21 against spec, plan, research and contract. CHK003 led to the definitions in SC-002.
