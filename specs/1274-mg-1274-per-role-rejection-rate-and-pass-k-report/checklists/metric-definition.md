# Metric Definition Checklist: Per-role rejection rate and pass^k report

**Purpose**: Requirements-quality review of the metric definitions, input rules and refusals
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Clarity

- [ ] CHK001 - Is pass^k defined by a formula, including the case of more than k repeats? [Clarity, Spec §FR-003]
- [ ] CHK002 - Is pass@k defined separately and stated never to be reported as pass^k? [Clarity, Spec §FR-004]
- [ ] CHK003 - Is a "task" defined, and is pooling across roles explicitly ruled out? [Clarity, Spec §FR-002]
- [ ] CHK004 - Is the rejection rate's denominator and its null rule specified? [Clarity, Spec §FR-005]

## Requirement Completeness

- [ ] CHK005 - Are every record key, its type and its allowed range specified, including what happens to unknown extra keys? [Completeness, Spec §FR-001]
- [ ] CHK006 - Is the treatment of tasks with fewer than k repeats specified for each metric? [Completeness, Spec §FR-003, §Clarifications]
- [ ] CHK007 - Are the report's fields, ordering and number format specified? [Completeness, Spec §FR-006, Edge Cases]

## Scenario and Edge Coverage

- [ ] CHK008 - Is each refusal (invalid line, duplicate, bad counts, usage, unreadable file) given an exit code and an error code? [Coverage, Spec §FR-007]
- [ ] CHK009 - Are empty input, a role with no complete task and a role with zero proposals covered? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK010 - Does the acceptance fixture give numbers that separate pass^k from pass@k and per-role from pooled values? [Measurability, Spec §US1, §SC-002]

## Non-Functional

- [ ] CHK011 - Is the no-provider, no-network, files-only constraint stated as a requirement? [Coverage, Spec §FR-008]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
