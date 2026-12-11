# Review Checklist: RP-200 F0 receipt review requirements quality

**Purpose**: Unit tests for the requirements of the F0 receipt review table (non-writer rule, no prose closure,
outcome-blind inputs, receipt hashes, engineering handoff)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is done.
Evaluated by the feature agent at the research lead's request (CLAUDE.md: checklists reviewed before analyze); the
evaluation pass and the fixes it caused are in Notes.

## Requirement Completeness

- [x] CHK001 Are all 12 rows and their source (b103 §4.3, commit) named so no row can be added or dropped silently? [Completeness, Spec §FR-001]
- [x] CHK002 Is a separate row for MG-1096 required, with its predecessors and what counts as its receipt? [Completeness, Spec §FR-006]
- [x] CHK003 Are the fields of each row (rule text, expected value, source, predecessors, receipt, reviewer role, verdict, missing piece) all specified? [Completeness, Spec §Key Entities]
- [x] CHK004 Is the record of verdict changes (review log with date, reviewer and hash) required? [Completeness, Spec §FR-007]
- [x] CHK005 Is the engineering handoff content (receipt owed per predecessor id) specified? [Completeness, Spec §FR-008, §SC-005]

## Requirement Clarity

- [x] CHK006 Is "non-writer reviewer" defined to exclude both the receipt writer and the table writer? [Clarity, Spec §Context Terms]
- [x] CHK007 Is "receipt" defined so that a message or summary cannot count as one? [Clarity, Spec §Context Terms]
- [x] CHK008 Is "prose closure" defined as a testable condition? [Clarity, Spec §Context Terms]
- [x] CHK009 Are the run conditions of a receipt (exact binary, zero sends, mock provider) stated where design §21 needs them? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK010 Is the reported b103 state kept apart from the research verdict, so 9 FAIL/3 BLOCKED is not read as a review result? [Consistency, Spec §FR-012, Clarifications]
- [x] CHK011 Do the counts rules (12 counted, row 13 apart) agree across FR-006, FR-007 and SC-004? [Consistency]
- [x] CHK012 Is the writer's permitted action (dated "observed" note only) consistent between FR-005, FR-012 and the clarification? [Consistency]

## Acceptance Criteria Quality

- [x] CHK013 Can SC-002 ("0 rows closed by prose") be checked mechanically (PASS rows without a 64-hex hash = 0)? [Measurability, Spec §SC-002]
- [x] CHK014 Is the end state of SC-003 defined for rows that cannot close (OPEN with missing piece, never blank)? [Measurability, Spec §SC-003]
- [x] CHK015 Is the scope check (no product or frozen file changed) measurable from the diff? [Measurability, Spec §SC-006]

## Scenario and Edge Case Coverage

- [x] CHK016 Are hash mismatch, binary mismatch and non-zero sends covered as exception outcomes? [Coverage, Spec §Edge Cases, US2]
- [x] CHK017 Is the case of one receipt covering several rows (MG-1134 rows 10-12) addressed? [Coverage, Spec §Edge Cases]
- [x] CHK018 Is a design change after review (RP-190 lock) or a ledger id split handled without silent edits? [Coverage, Spec §Edge Cases]
- [x] CHK019 Is the owner-action row (row 5 probe) addressed without research requesting or funding it? [Coverage, Spec §Edge Cases]

## Non-Functional (outcome-blind, scope, privacy)

- [x] CHK020 Are the forbidden inputs (cells file, MidiGenesis-out, rulings outcome sections, RC1 results, holdout) listed? [Security, Spec §FR-009]
- [x] CHK021 Are frozen and registration-listed files named as read-only? [Constraint, Spec §FR-010]
- [x] CHK022 Is the no-product-change boundary (src, tests, tools, scripts, CMake, MG specs) stated? [Constraint, Spec §FR-008]

## Dependencies and Assumptions

- [x] CHK023 Are the engineering predecessor ids per row listed and their source (ledger entry, b148 row 8) stated? [Dependency, Spec §Input, Assumptions]
- [x] CHK024 Is the dependence on design v6.5 (pre-lock) stated with how a later change is handled? [Assumption, Spec §Assumptions]

## Notes

- Evaluation 2026-12-10: first pass found CHK004 (no review log), CHK009 (run conditions unstated), CHK016 (non-zero
  sends) and CHK018 (ledger id split) unmet; spec fixed (FR-002, FR-007, two edge cases); second pass 24/24.
