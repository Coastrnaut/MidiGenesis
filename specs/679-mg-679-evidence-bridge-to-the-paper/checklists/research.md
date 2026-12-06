# Research-only Requirements Quality Checklist: Evidence bridge to the paper

**Purpose**: Merge-gate review of how MG-679 requirements are written (research-only domain set)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met.

## Completeness

- [x] CHK001 Does every behaviour (listing, rendering, check, every planted failure) have Given/When/Then scenarios? [Completeness, Spec §US1, §US2]
- [x] CHK002 Are all row fields enumerated, including what appears when no result exists? [Completeness, Spec §FR-002, §Edge Cases]
- [x] CHK003 Is the behaviour for not_estimable and not_run results (reason, no effect size) specified? [Completeness, Spec §Edge Cases]

## Clarity

- [x] CHK004 Is the status taxonomy defined as a mapping from result outcomes? [Clarity, Spec §FR-002, Plan §Design]
- [x] CHK005 Is "without selection" made measurable (every entry exactly once, in order; null and contrary included)? [Clarity, Spec §FR-001, §SC-001]
- [x] CHK006 Is "the paper tables" defined (which file, what rows)? [Clarity, Spec §FR-005]

## Existence

- [x] CHK007 Does every named file, command and test exist or get created by this feature (evidence.py, registry.json, registry.md, results/README.md, governance.r6_results_registry)? [Existence, Plan §Project Structure]
- [x] CHK008 Are the inputs named precisely (frozen experiments file, E-NN result and manifest files)? [Existence, Spec §Assumptions]

## Traceability

- [x] CHK009 Is the paper reason (C20-R3, inventory.md) and the ledger record (MG-679 / R6-058) cited? [Traceability, Spec §Input]
- [x] CHK010 Does every acceptance scenario map to the named test and the evidence log? [Traceability, Spec §FR-007, §SC-004]

## Scope and constraints

- [x] CHK011 Is it stated that there is no product change beyond test registration? [Scope, Spec §Input, Plan §Summary]
- [x] CHK012 Are offline, 0 USD and no paper edits stated, consistent with the Clarifications? [Constraints, Spec §FR-008]
- [x] CHK013 Is `python -I` and the experiments-folder Python rule stated? [Constraints, Plan §Constitution Check]
- [x] CHK014 Is it stated that no adjusted p is listed (raw p only; Holm in R6-090)? [Consistency, Spec §Edge Cases]

## Notes

- Review per preamble S4.1.
