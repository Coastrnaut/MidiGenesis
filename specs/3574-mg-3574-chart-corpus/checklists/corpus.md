# Corpus Requirements Checklist: MG-3574

**Purpose**: Requirements quality for the manifest and the corpus run
**Created**: 2026-12-14
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text meets the item; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 Are the files that make up one song row (raw reply, effective source, delivered MIDI) each named with a selection rule? [Completeness, Spec §FR-003, §FR-004]
- [x] CHK002 Is the rule for which folders become rows, and which are reported as skipped, stated? [Completeness, Spec §FR-002, §FR-006]
- [x] CHK003 Are the corpus table's columns and their order fully listed? [Completeness, Spec §FR-007]
- [x] CHK004 Are the totals' fields and their scope (per dialect and overall) stated? [Completeness, Spec §FR-009]
- [x] CHK005 Are requirements stated for an unreadable delivered or replies folder and for a manifest with no rows? [Gap, Edge Case]

## Requirement Clarity

- [x] CHK006 Is "raw first pass" defined by what is rebuilt and what it is compared with? [Clarity, Spec §FR-008]
- [x] CHK007 Is the text judged for raw first pass unambiguous for multi-turn replies? [Clarity, Spec §Clarifications]
- [x] CHK008 Are "matched", "mismatched" and "failed" defined so every row lands in exactly one? [Clarity, Spec §FR-009]
- [x] CHK009 Is the source of the funk build date and its effect on results stated? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK010 Is the manifest format consistent with the MG-3572 manifest reader (required columns present, extra columns allowed)? [Consistency, Spec §FR-001]
- [x] CHK011 Are the corpus command's outcome and exit codes consistent with `studio chart parity`? [Consistency, Spec §Clarifications]
- [x] CHK012 Does "a documented mismatch still counts as a fail" agree with the totals definition? [Consistency, Spec §FR-009, §US2]

## Acceptance Criteria Quality

- [x] CHK013 Can SC-001..SC-004 each be judged from the command output alone? [Measurability, Spec §SC]

## Non-Functional and Safety

- [x] CHK014 Are the holdout refusal and its timing (before any read) stated for every path, including manifest contents? [Coverage, Spec §FR-010]
- [x] CHK015 Are the read-only, overwrite and offline rules stated? [Coverage, Spec §FR-011]
- [x] CHK016 Is the operator precondition (factory stopped, window reset, 035/002 first) stated and kept out of product behaviour? [Assumption, Spec §FR-012]
