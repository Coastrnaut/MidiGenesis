# Recurrence Split Requirements Checklist: MG-2589

**Purpose**: Unit tests for the requirements of the within-section / cross-section recurrence split
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 - Are all new report fields named with their level (section, theme, top level)? [Completeness, Spec §FR-001..003, contracts/theme-check-recurrence.md]
- [ ] CHK002 - Is the value of each new field defined for a non-checkable theme and for an unchecked report? [Completeness, Spec §Edge Cases, §FR-003]
- [ ] CHK003 - Is the one-section song case defined for the return share? [Edge Case, Spec §FR-001]

## Requirement Clarity

- [ ] CHK004 - Is "within-section repeat" defined as a count rule rather than an adjective? [Clarity, Spec §Key Entities, §FR-001]
- [ ] CHK005 - Is "cross-section return" defined with its denominator? [Clarity, Spec §FR-001]
- [ ] CHK006 - Is it stated which notes are read (tagged only) and how a statement is recognised (the existing rule)? [Clarity, Spec §FR-004, Clarifications]

## Requirement Consistency

- [ ] CHK007 - Are the counts consistent with the realised-share threshold (stated as independent of it) in both edge cases and clarifications? [Consistency, Spec §Clarifications, §Edge Cases]
- [ ] CHK008 - Do the field names in the contract match the data model? [Consistency, data-model.md, contracts/]

## Acceptance Criteria Quality

- [ ] CHK009 - Do the acceptance scenarios give exact expected numbers for both planted songs? [Measurability, Spec §US1]
- [ ] CHK010 - Is the planted-revert failure mode of backlog.r8_316.ac01 stated? [Acceptance Criteria, Spec §US1 scenario 4]

## Compatibility and Non-Functional

- [ ] CHK011 - Is it required that no CHART-read metric (longform.theme_recurrence included) changes? [Coverage, Spec §FR-005]
- [ ] CHK012 - Is the schema-id and existing-field stability stated? [Compatibility, Spec §FR-004]
- [ ] CHK013 - Are determinism, offline and Qt-free constraints stated? [Non-Functional, Spec §FR-006]

## Scope and Assumptions

- [ ] CHK014 - Are the out-of-scope ACs 2-6 listed so they stay open in the ledger? [Scope, Spec §Assumptions]
- [ ] CHK015 - Is the assumption that the theme check is the "motif-recurrence report" recorded with its rationale? [Assumption, research.md R1]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
