# Refactor Safety Checklist: no include loop

**Purpose**: Requirements quality of a change that must not alter results
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Completeness

- [ ] CHK001 Are all moved definitions named, so nothing is left behind by accident? [Completeness, Spec Â§FR-002]
- [ ] CHK002 Is the fate of the old names specified for existing callers? [Completeness, Spec Â§FR-003]
- [ ] CHK003 Are both table edits specified (the row and the loop mark)? [Completeness, Spec Â§FR-004]

## Clarity

- [ ] CHK004 Is "loop" defined well enough to judge when it is gone? [Clarity, Spec Â§Assumptions]
- [ ] CHK005 Is "no result may change" tied to named outputs? [Clarity, Spec Â§FR-005]

## Consistency

- [ ] CHK006 Do the ledger text and the spec agree on the proving test, and is the difference explained? [Conflict, Spec Â§Assumptions]
- [ ] CHK007 Is the chosen module consistent with the rule against new edges? [Consistency, Spec Â§FR-006]

## Measurability and coverage

- [ ] CHK008 Can every success criterion be counted? [Measurability, Spec Â§SC-001..SC-004]
- [ ] CHK009 Is the return of the loop covered as a failure case? [Coverage, Spec Â§US1-3]
- [ ] CHK010 Are the empty band and the drum track covered? [Edge Case]
