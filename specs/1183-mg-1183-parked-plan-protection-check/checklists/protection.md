# Protection Requirements Checklist: parked plan protection check

**Purpose**: Unit tests for the requirements of MG-1183 (protected list, wave rule, presence, list growth, planted cases, no-delete boundary)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is implemented.

## Requirement Clarity

- [ ] CHK001 - Does FR-001 say how spec folders are named when two folders share a number (1112-1116)? [Ambiguity, Spec §FR-001]
- [ ] CHK002 - Is "DV rows" defined given backlog.md writes the handles as one range `DV-01..DV-12`, not twelve rows? [Conflict, Spec §FR-003, §SC-002]
- [ ] CHK003 - Is "parent folder" of a protected source defined as a plain path-prefix rule? [Clarity, Edge Cases, Spec §FR-002]
- [ ] CHK004 - Are the four disposition words given as exact strings? [Clarity, Spec §FR-002]
- [ ] CHK005 - Is "section 11 text is readable" defined (which marker counts as present)? [Clarity, US2 scenario 3]

## Requirement Completeness

- [ ] CHK006 - Is the protected-list entry for a parked id with no folder yet specified in a requirement, not only in Edge Cases? [Completeness, Edge Cases, Spec §FR-004]
- [ ] CHK007 - Are exit codes and the unreadable-list case specified? [Gap, Exception Flow]
- [ ] CHK008 - Is the in-place edit allowance (re-point inside a parked source) stated as a requirement? [Completeness, Edge Cases]
- [ ] CHK009 - Is how the ledger identifies "the parked documentation phase" named (field and value)? [Gap, Spec §FR-004]
- [ ] CHK010 - Is the behaviour when no wave list exists yet stated (pass with zero rows)? [Gap, Assumptions]

## Requirement Consistency

- [ ] CHK011 - Do FR-001's listed ranges match US3 scenario 1 (MG-1171..1183 included in both)? [Consistency, Spec §FR-001, US3]
- [ ] CHK012 - Is FR-007's planted set the same three cases as SC-003 and the Clarifications? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK013 - Is SC-004 (after unparking) attributed to a named later check rather than this feature's test? [Measurability, Spec §SC-004]
- [ ] CHK014 - Is the "no file moved or deleted" boundary (FR-008) measurable at delivery? [Measurability, Spec §FR-008]

## Scenario and Edge Case Coverage

- [ ] CHK015 - Is the holdout exclusion (never read `out/r6-holdout`) stated as a requirement? [Coverage, Edge Cases]
- [ ] CHK016 - Is the unparking path (row removal only with an `unparked.tsv` row) consistent between FR-005 and Edge Cases? [Consistency, Edge Cases]

## Non-Functional Requirements

- [ ] CHK017 - Is a run-time bound for the check stated? [Gap, Non-Functional]
- [ ] CHK018 - Is the no-regex rule stated (FR-009)? [Completeness, Spec §FR-009]

## Dependencies and Assumptions

- [ ] CHK019 - Are MG-1099 amendment 002, MG-1125's wave list format and the disposition-list path named as inputs with their state at this base? [Dependency, Assumptions]
