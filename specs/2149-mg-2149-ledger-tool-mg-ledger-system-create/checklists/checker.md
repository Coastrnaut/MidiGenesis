# Checker Requirements Quality Checklist: MG-2149

**Purpose**: Unit tests for the requirements of the research ledger status and evidence-pointer rules
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met.

## Requirement Completeness

- [x] CHK001 Is the AC-1 fail case (a checker accepting free-text statuses) covered by a named requirement and planted case? [Spec §FR-002, §FR-007]
- [x] CHK002 Are all pointer kinds the research ledger uses today (file, folder, line, range, anchor, commit, branch, web address) assigned to a counted kind? [Spec §FR-003, §Edge Cases]
- [x] CHK003 Is every failure reason given with its exact output text? [Spec §FR-004, contracts/ledger-evidence.md]

## Requirement Clarity

- [x] CHK004 Is "free text" defined by exclusion (not exactly one of four words), with examples of case, spaces and remarks? [Spec §Clarifications, §FR-002]
- [x] CHK005 Is the word rule for a path precise enough to tell `16/16` and `A/B/C/D` from paths? [Spec §FR-003, §Edge Cases]
- [x] CHK006 Is "absolute" defined so that a web address is not caught? [Spec §Clarifications, §FR-004]

## Requirement Consistency

- [x] CHK007 Do the counts in the evidence line agree between spec, plan, contract and research measurement? [Consistency]
- [x] CHK008 Is the decision that prose-only evidence passes consistent with MG-3444's choice for done items without evidence? [Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK009 Are SC-001 and SC-002 countable from planted cases alone? [Spec §SC-001, §SC-002]
- [x] CHK010 Is SC-003 (the research file passes) checkable without CTest reading research files? [Spec §SC-003, §FR-006]

## Constraints

- [x] CHK011 Is it stated that CTest never reads `docs/lab/paper/ledger.json` and that no research file is edited? [Spec §FR-006, §Assumptions]
- [x] CHK012 Is read-only and offline behaviour required? [Spec §FR-001]

## Notes

- Reviewed 2026-12-21 right after generation, before analyze. Fixed: CHK002 (spec edge case now says branch names
  and web addresses count as paths). All 12 items met.
