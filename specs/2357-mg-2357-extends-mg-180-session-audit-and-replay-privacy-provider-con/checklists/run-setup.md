# Run Setup and Comparison Requirements Quality Checklist: MG-2357

**Purpose**: Unit tests for the run-setup and comparison requirements
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Completeness

- [ ] CHK001 - Are all run-setup fields listed, including how undeclared values are recorded? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the task contract defined as an exact field subset with a stable fingerprint? [Completeness, Spec §FR-003]
- [ ] CHK003 - Are the per-run facts of a comparable result listed? [Completeness, Spec §FR-005]

## Fairness of comparison

- [ ] CHK004 - Is it specified what happens when any contract field is unknown on either side? [Clarity, Gap]
- [ ] CHK005 - Is a contract change within one run defined and its effect on comparability stated? [Coverage, Spec §FR-010]
- [ ] CHK006 - Is the separation between contract fields and per-provider parameters explicit? [Clarity, Spec §Edge Cases]
- [ ] CHK007 - Is ranking or quality judgement excluded? [Consistency, Spec §FR-011]

## Privacy

- [ ] CHK008 - Is text (prompt, brief, answer, transcript) excluded from the setup and the comparison output? [Coverage, Spec §FR-002, §FR-011]
- [ ] CHK009 - Is the no-text rule measurable? [Measurability, Spec §SC-003]
- [ ] CHK010 - Are tests limited to mocks and replays, with mock runs labelled? [Constraint, Spec §FR-009]

## Compatibility

- [ ] CHK011 - Are old audits required to read unchanged and never be rewritten? [Coverage, Spec §FR-006]
- [ ] CHK012 - Is the reading of the truncated ledger acceptance text documented? [Assumption, Spec §Extends]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
