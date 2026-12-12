# Refactor Safety Checklist: no include loop

**Purpose**: Requirements quality of a change that must not alter results
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Completeness

- [X] CHK001 Are all moved definitions named, so nothing is left behind by accident? [Completeness, Spec Â§FR-002]
- [X] CHK002 Is the fate of the old names specified for existing callers? [Completeness, Spec Â§FR-003]
- [X] CHK003 Are both table edits specified (the row and the loop mark)? [Completeness, Spec Â§FR-004]

## Clarity

- [X] CHK004 Is "loop" defined well enough to judge when it is gone? [Clarity, Spec Â§Assumptions]
- [X] CHK005 Is "no result may change" tied to named outputs? [Clarity, Spec Â§FR-005]

## Consistency

- [X] CHK006 Do the ledger text and the spec agree on the proving test, and is the difference explained? [Conflict, Spec Â§Assumptions]
- [X] CHK007 Is the chosen module consistent with the rule against new edges? [Consistency, Spec Â§FR-006]

## Measurability and coverage

- [X] CHK008 Can every success criterion be counted? [Measurability, Spec Â§SC-001..SC-004]
- [X] CHK009 Is the return of the loop covered as a failure case? [Coverage, Spec Â§US1-3]
- [X] CHK010 Are the empty band and the drum track covered? [Edge Case]

## Review 2026-12-12

Each item was read against spec.md, plan.md and the contracts.

- CHK001: Met: the band, its text, the role window and the pitched-track rule are listed; the contract repeats them.
- CHK002: Met: they stay and mean the same definitions.
- CHK003: Met: FR-004 names both.
- CHK004: Met: two modules including each other directly, as the table marks it; the longer path is named as out of scope.
- CHK005: Met: finding texts, register plans, windows and band texts are named.
- CHK006: Met: the ledger's test name is explained as a different check and the right one is named.
- CHK007: Met: both modules already have a recorded theory edge (research R1).
- CHK008: Met: files, rows, edited callers and equal windows are counts.
- CHK009: Met: scenario 3 requires a named failure.
- CHK010: Met: both are listed under Edge Cases.
