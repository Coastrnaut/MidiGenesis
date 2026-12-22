# Refusals Requirements Checklist: chart-replace entry fields (MG-4142)

**Purpose**: Unit tests for the requirements of the entry refusals (field/lane distinction, order, line naming, exit
codes, unchanged refusals, byte rule, planted faults)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean anything is built.

## Requirement Completeness

- [ ] CHK001 Are the allowed fields of both entry kinds listed, with which are required and which optional? [Completeness, Spec §FR-001]
- [ ] CHK002 Is each of the five ledger mistakes given its own scenario with code, exit and what the message names? [Completeness, Spec §US1]
- [ ] CHK003 Is the refusal for a `lane` that is missing or not a string specified? [Completeness, Spec §Clarifications, Edge Cases]

## Requirement Clarity

- [ ] CHK004 Is "the line" defined for a missing field, which has no line of its own? [Clarity, Spec §Clarifications]
- [ ] CHK005 Is the order of checks fixed so one request gets exactly one refusal? [Clarity, Spec §FR-003, Edge Cases]
- [ ] CHK006 Is the boundary between a field mistake (5) and an unknown lane (2) stated without overlap? [Clarity, Spec §FR-002, §FR-004]

## Requirement Consistency

- [ ] CHK007 Are the exit codes consistent with the ledger AC (5 for fields, 2 for NOPE) and with MG-3749's split? [Consistency, Spec §Assumptions]
- [ ] CHK008 Do US2 and FR-004 say the same about the unknown-lane message (unchanged)? [Consistency, Spec §US2, §FR-004]
- [ ] CHK009 Does the plan's test registration match the spec's test claims without a contradictory sentence? [Consistency, Plan §Technical Context]

## Scenario and Edge Case Coverage

- [ ] CHK010 Are the existing refusals that must stay unchanged named one by one? [Coverage, Spec §FR-005, §US3]
- [ ] CHK011 Is the case of several mistakes in one entry covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 Is `generated` kept as an allowed optional field in both kinds? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 Is "no --out on a refusal" stated for the new refusals? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK014 Is the planted fault (the old message) defined so each field case fails against it? [Measurability, Spec §US1 scenario 6, §SC-001]
- [ ] CHK015 Is the byte rule measurable (which written files are compared, against what)? [Measurability, Spec §SC-004, Plan §Byte rule]
- [ ] CHK016 Does each ledger AC map to a story, an FR and an SC? [Traceability, Spec §Traceability]

## Dependencies and Scope

- [ ] CHK017 Is it stated whether the MCP or the studio has the same request path? [Scope, Spec §Assumptions]
- [ ] CHK018 Are files shared with the other ids of this branch, and files owned by other slots, named? [Dependency, Plan §Shared with]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
