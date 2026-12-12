# Data Safety Checklist: Offline song indexes in the results repository

**Purpose**: Review whether the requirements protect the stored songs and keep the counts honest
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written, not that the code is done.

## Completeness and clarity

- [ ] CHK001 Are the entries, the index path, the columns and the sort order stated exactly? [Clarity, Spec FR-001, FR-002]
- [ ] CHK002 Is it stated which files count as songs, including other letter cases? [Clarity, Spec FR-002, Edge Cases]
- [ ] CHK003 Is the holdout exclusion defined for folders and files, and for the moment before they are entered? [Completeness, Spec FR-003]
- [ ] CHK004 Is the source stated to be read-only, with the only write place named? [Completeness, Spec FR-004]

## Edge cases and recovery

- [ ] CHK005 Is the behaviour defined for an index that already exists, with equal and with other content? [Coverage, Spec FR-005]
- [ ] CHK006 Is the behaviour defined for a missing entry, an entry without songs and an unsafe path? [Coverage, Spec FR-008]
- [ ] CHK007 Is the state after a failed or interrupted run defined, and how to continue? [Recovery, Gap]

## Consistency and measurability

- [ ] CHK008 Can the counts, the byte-identical second run and the hash match each be measured? [Measurability, Spec SC-001..SC-003]
- [ ] CHK009 Is it stated that a different real count is reported and never adjusted? [Clarity, Spec FR-006, SC-001]
- [ ] CHK010 Do the entry list and the E01, E02, E07 and E29 clarifications agree? [Consistency, Spec FR-001, Clarifications]
- [ ] CHK011 Is it stated who commits the result and when? [Assumption, Spec Assumptions, SC-004]

## Notes

- `/speckit-implement` reads these markers and does not change them.
