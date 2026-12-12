# Inventory Review Checklist: docs/lab dispositions and the first main batch

**Purpose**: Unit tests for the requirements of the disposition table, the summary and batch 1
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text satisfies the item; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Is the set of in-scope paths defined exactly, including both trees and the holdout filter? [Completeness, Spec §Terms]
- [x] CHK002 Are all ten table columns named with their meaning? [Completeness, Spec §FR-001, data-model]
- [x] CHK003 Is every disposition value and every main action value listed with its meaning? [Completeness, Spec §Terms]
- [x] CHK004 Is "protected file" defined with every class it covers (frozen, registration, evidence, records, parked, ledger, rules)? [Completeness, Spec §Terms]
- [x] CHK005 Are the summary's required parts listed (counts, MB per area, merge groups, living list, retired-study index, owner questions)? [Completeness, Spec §FR-007]
- [x] CHK006 Does each of the eight items map to at least one requirement and get a status? [Traceability, Spec §FR-010]

## Requirement Clarity

- [x] CHK007 Is "reader" defined so code and doc readers can be counted the same way by anyone? [Clarity, Spec §Terms]
- [x] CHK008 Is "read through its folder" defined precisely enough to apply (RP-484)? [Clarity, Spec §Terms, research.md]
- [x] CHK009 Is "living document" defined so the under-40 count is reproducible? [Clarity, Spec §Terms]
- [x] CHK010 Is the form of a fixed reference stated exactly for plain mentions and Markdown links? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK011 Is "no deletion before X06" reconciled with the delete-from-main action without contradiction? [Consistency, Spec §Assumptions, §Clarifications]
- [x] CHK012 Do the batch eligibility rules match the protected-file definition and the code-reader rule? [Consistency, Spec §FR-002, §FR-003, §FR-008]
- [x] CHK013 Are the files the batch may edit consistent with the files research may not edit (FR-009)? [Consistency, Spec §Clarifications, §FR-009]

## Acceptance Criteria Quality

- [x] CHK014 Are the success criteria countable from the table and the branch alone? [Measurability, Spec §SC-001..005]
- [x] CHK015 Is the batch size limit stated as a number? [Measurability, Spec §FR-008]

## Scenario and Edge Case Coverage

- [x] CHK016 Is the case of a reader research may not edit (gated spec, engineering doc, ledger field) covered? [Edge Case, Spec §Edge Cases]
- [x] CHK017 Are ledger split locators and `research/paper:` pointers addressed as non-breaking? [Edge Case, Spec §Edge Cases]
- [x] CHK018 Are files that exist only on research/paper covered? [Coverage, Spec §FR-004]
- [x] CHK019 Are one-line "merged into" pointer files covered? [Edge Case, Spec §Edge Cases]

## Dependencies and Assumptions

- [x] CHK020 Is the reader-count floor (bare file names not counted) stated as an assumption? [Assumption, Spec §Assumptions]
- [x] CHK021 Are the prohibited files and the never-open files named? [Dependency, Spec §FR-009]
- [x] CHK022 Is the dependency on engineering (gate, merge, push by the PM) stated? [Dependency, Spec §User Story 3]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
