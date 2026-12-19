# Phase step length Requirements Quality Checklist: MG-1498

**Purpose**: Validate the requirements for the step length setting, default byte-identity and save/reopen before tasks
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item met; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 - Are the name, range, whole-number rule and default of the setting all stated? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the drift-bar rule stated for every step length, including 1? [Completeness, Spec §FR-003, US1 scenario 2]
- [ ] CHK003 - Is the bar from which step groups are counted defined, also for a section-local run? [Completeness, Clarifications]
- [ ] CHK004 - Is it stated where the person sees the setting after reopening? [Completeness, Clarifications, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 - Is "moves one step per step length" expressed as an exact offset formula? [Clarity, Spec §FR-002]
- [ ] CHK006 - Is "reopened song" defined (which saved form, no new storage)? [Clarity, Assumptions]
- [ ] CHK007 - Is "the second voice" tied to a defined part of the process? [Clarity, Assumptions]

## Requirement Consistency

- [ ] CHK008 - Is the default step length consistent with the claim of byte-identical output (same offset and drift bars as today)? [Consistency, Spec §FR-004, Clarifications]
- [ ] CHK009 - Do the range in FR-001, the edge cases and the clarifications state the same bounds (1..16)? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK010 - Are both named failures (moves every bar whatever the setting; setting lost on reopen) covered by a measurable success criterion? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK011 - Is the byte-identity claim measurable on a named seed set? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are invalid values (out of range, fractional) given a defined refusal naming the setting? [Edge Case, Spec §FR-006]
- [ ] CHK013 - Is a step length longer than the part addressed? [Edge Case, Edge Cases]
- [ ] CHK014 - Is it stated that other processes do not gain the setting and are unchanged? [Coverage, Edge Cases]

## Dependencies & Assumptions

- [ ] CHK015 - Is the reliance on the existing parameter, song text and catalogue mechanisms documented? [Assumption, Plan, Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
