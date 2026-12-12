# Records Requirements Checklist: Research ledger and records hygiene

**Purpose**: Unit tests for the requirements of the five ledger-hygiene items (RP-723, RP-591, RP-388, RP-485, RP-385)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality question satisfied by spec, plan or contract. It
does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Does every one of the 32 findings have a requirement or a named answer place (FR, edge case or ask)? [Completeness, Spec §FR-001..FR-013, SC-002]
- [x] CHK002 Are the documents to be written named by path, with their sections defined? [Completeness, Spec §FR-001, FR-006, FR-008; contracts/documents.md]
- [x] CHK003 Is the content of an engineering ask defined (item, what, where, acceptance with a planted failing input)? [Completeness, Spec §FR-012, Story 4]
- [x] CHK004 Are the proposed stale-title fixes for RP-094..097, RP-105, RP-132 and RP-135 required? [Completeness, Spec §FR-011]
- [x] CHK005 Are the nine fixed research checklist items required in one place? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK006 Is "done" defined for proposed statuses so it cannot be claimed for an item waiting on the owner or engineering? [Clarity, Spec §Clarifications]
- [x] CHK007 Are the review_status codes and answer codes a-d spelled out rather than left as "fixed codes"? [Clarity, Spec §FR-006; research.md]
- [x] CHK008 Is the five-record spot-check sample fixed before the check and named? [Clarity, Spec §FR-009; plan.md]
- [x] CHK009 Is "internal evidence" for the project's own experiments defined, with what it is excluded from? [Clarity, Spec §FR-006, Story 2]

## Requirement Consistency

- [x] CHK010 Is the open owner decision on ledger count and home stated the same way in spec, plan and research? [Consistency, Spec §FR-004; research.md]
- [x] CHK011 Do the correction-practice rule and the edge cases agree that registered files are never edited? [Consistency, Spec §FR-010, Edge Cases]
- [x] CHK012 Does the RP-385 scope (convention now, move later) agree between the clarification, edge cases and FR-006? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK013 Can SC-001 (0 undefined keys) be checked by reading the ledger and the schema? [Measurability, Spec §SC-001]
- [x] CHK014 Can SC-004 (no forbidden path changed) be checked against a named starting commit? [Measurability, Spec §SC-004; quickstart.md]

## Scenario and Edge Case Coverage

- [x] CHK015 Are standing actions for other people or later times (resume paused reviews, carry deviation items) covered without being done here? [Coverage, Spec §Edge Cases]
- [x] CHK016 Are generated registers protected from hand edits, with the change routed to a follow-up? [Edge Case, Spec §Edge Cases]

## Research Record Rules (fixed items)

- [x] CHK017 Are the frozen and registered files the work could touch listed, with the rule that they stay unchanged? [Spec §FR-014]
- [x] CHK018 Is outcome-blindness stated (applies, or not applicable with a reason)? [Gap]
- [x] CHK019 Is the holdout rule stated (no holdout path read; searches prune it)? [Spec §FR-014]
- [x] CHK020 Are sources limited to committed repository records with path and line, and quotes kept short? [Gap]
- [x] CHK021 Is fabricated listening or human evidence excluded? [Gap]
- [x] CHK022 Is "no paid call" stated? [Gap]
- [x] CHK023 Is the exploratory or confirmatory status of any number stated, or not applicable? [Gap]
- [x] CHK024 Are evidence files for each FR named, with the commit that holds them? [Spec §SC-002; contracts/documents.md]
- [x] CHK025 Do hand-offs to engineering name the proposed change and its acceptance test, with no MG id written by research? [Spec §FR-012]
- [x] CHK026 Is plain English with no pattern-matching knowledge required for new text? [Spec §FR-015]

## Notes

- Review 2026-12-12: 26/26 ticked. Fixes: CHK018, CHK020-CHK023 were gaps, closed by FR-016; CHK024 by FR-018; CHK001 needed the spec-retirement finding of RP-723 placed, closed by FR-017.
