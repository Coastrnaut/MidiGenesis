# Run Setup and Comparison Requirements Quality Checklist: MG-2357

**Purpose**: Unit tests for the run-setup and comparison requirements
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Completeness

- [x] CHK001 - Are all run-setup fields listed, including how undeclared values are recorded? [Completeness, Spec §FR-001] — met: FR-001, last sentence (unknown for undeclared host values, absent for parameters the request does not carry)
- [x] CHK002 - Is the task contract defined as an exact field subset with a stable fingerprint? [Completeness, Spec §FR-003] — met: FR-003 lists the six fields and asks for a stable hash of exactly those
- [x] CHK003 - Are the per-run facts of a comparable result listed? [Completeness, Spec §FR-005] — met: FR-005, with the unknown latency and unreported usage cases

## Fairness of comparison

- [x] CHK004 - Is it specified what happens when any contract field is unknown on either side? [Clarity, Gap] — met: the gap is closed by FR-004, last sentence, and US2 scenario 3
- [x] CHK005 - Is a contract change within one run defined and its effect on comparability stated? [Coverage, Spec §FR-010] — met: FR-010 and the first two clarifications (another brief is a change, a follow-up turn is not)
- [x] CHK006 - Is the separation between contract fields and per-provider parameters explicit? [Clarity, Spec §Edge Cases] — met: first edge case; effort and temperature are run facts, the budget is contract
- [x] CHK007 - Is ranking or quality judgement excluded? [Consistency, Spec §FR-011] — met: FR-011 and the sixth clarification

## Privacy

- [x] CHK008 - Is text (prompt, brief, answer, transcript) excluded from the setup and the comparison output? [Coverage, Spec §FR-002, §FR-011] — met: FR-002 for the setup, FR-011 and the last clarification for the comparison
- [x] CHK009 - Is the no-text rule measurable? [Measurability, Spec §SC-003] — met: SC-003 "0 characters"
- [x] CHK010 - Are tests limited to mocks and replays, with mock runs labelled? [Constraint, Spec §FR-009] — met: FR-009

## Compatibility

- [x] CHK011 - Are old audits required to read unchanged and never be rewritten? [Coverage, Spec §FR-006] — met: FR-006 and US1 scenario 2
- [x] CHK012 - Is the reading of the truncated ledger acceptance text documented? [Assumption, Spec §Extends] — met: Extends, last sentence in brackets

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
