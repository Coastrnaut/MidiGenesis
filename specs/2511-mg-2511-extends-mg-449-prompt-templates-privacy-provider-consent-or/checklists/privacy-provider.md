# Privacy-provider Requirements Checklist: MG-2511

**Purpose**: Requirements quality for screening strictness and the truthfulness of its explanation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are all explanation parts (code, field, position, found, why, writing systems, fix) listed? [Completeness, Spec §FR-002]
- [x] CHK002 Is the list of characters with a writing-system note fixed? [Completeness, Spec §FR-003]
- [x] CHK003 Are phrase and artist hits covered, not only hidden characters? [Coverage, Spec §US1/AC5]
- [x] CHK004 Is the clean-text case defined (no explanation)? [Completeness, Spec §US1/AC6]

## Requirement Clarity

- [x] CHK005 Is "position" defined (code points from 1; 0 for the whole text)? [Clarity, Spec §Clarifications, §Edge Cases]
- [x] CHK006 Is the order of explanations defined for a text and for a template? [Clarity, Spec §FR-004, §Clarifications]
- [x] CHK007 Is the cap (8 per field plus a count line) stated? [Clarity, Spec §FR-004, §Edge Cases]

## Requirement Consistency

- [x] CHK008 Is FR-001 (unchanged screening) consistent with SC-002 (0 changes over built-in templates)? [Consistency]
- [x] CHK009 Does the "never echo the hidden character" rule agree with "found names the code point"? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..003 countable? [Measurability, Spec §SC]
- [x] CHK011 Is the planted fault defined with its expected outcome? [Measurability, Spec §FR-005]

## Privacy and Non-Functional

- [x] CHK012 Is it stated that the screening is not widened (hidden text still refused)? [Constitution, Spec §FR-001, §Assumptions]
- [x] CHK013 Is it stated that no provider or network is involved? [Privacy, Spec §FR-005]
- [x] CHK014 Is the explanation language stated (English) and the writing-system names? [Clarity, Spec §Assumptions]
- [x] CHK015 Do the fixes avoid steering toward artist imitation (artist fix uses genre and arrangement terms)? [Constitution, research.md]

## Dependencies and Scope

- [x] CHK016 Is the template panel display named as a split? [Scope, Spec §Assumptions]
- [x] CHK017 Is the source of the writing-system facts named? [Traceability, research.md]

## Notes

- `/speckit-implement` reads this checklist but does not change its markers.

## Review notes (2026-12-22, per item)

- CHK001: FR-002 and Key Entities list code, field, position, found, why, writing systems, fix.
- CHK002: FR-003 fixes the seven code points; all others carry no note.
- CHK003: US1/AC5 covers the instruction phrase and the artist reference, each with its own fix (fixed in this commit).
- CHK004: US1/AC6 (no hit, no explanation).
- CHK005: Clarifications Q1 (code points from 1) and Edge Cases (0 = whole text for invalid UTF-8).
- CHK006: FR-004 (text order, fields in screening order) and Clarifications Q3.
- CHK007: FR-004 and Edge Cases (8 per field plus a count line).
- CHK008: FR-001 (same refusals) and SC-002 (0 changes) say the same thing.
- CHK009: Edge Cases (never echoes the character) agrees with FR-002 (found = code point and name).
- CHK010: SC-001 3 of 3, SC-002 0 changes, SC-003 1 of 1.
- CHK011: FR-005 defines the planted fault (generic message only) and its outcome (caught).
- CHK012: FR-001 and Assumptions (no widening).
- CHK013: FR-005 (no provider, no network).
- CHK014: Assumptions (English wording, writing-system names in English).
- CHK015: US1/AC5 (fixed in this commit) and research.md: the artist fix uses genre and arrangement terms.
- CHK016: Assumptions (studio template panel is a split).
- CHK017: research.md cites the Unicode Standard chapter on format characters for the writing-system uses.
