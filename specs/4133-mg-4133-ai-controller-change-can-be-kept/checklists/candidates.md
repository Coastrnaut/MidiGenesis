# Candidates Checklist: A paid AI edit that changes only controllers or bends can be kept and applied

**Purpose**: Requirement quality for keeping paid replies, the unchanged rule, record ids and no resend
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.
`/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [x] CHK001 - Is the exact condition for `candidate.unchanged` stated, including what is left out of the comparison? [Completeness, Spec §FR-001, Clarifications] (met: FR-001 and the third clarification: equal in everything except the id counter) (reader ae11, 2026-12-23: right)
- [x] CHK002 - Are the refusal words for an unchanged result specified? [Completeness, Spec §FR-001] (met: FR-001: "it changes nothing in the song"; contract gives the full words) (reader ae11, 2026-12-23: right)
- [x] CHK003 - Is it specified which records carry the whole-result hash and which keep today's text? [Completeness, Spec §FR-002] (met: FR-002 after its 12-22 edit: anything besides notes carries the hash; notes-only and older records keep theirs) (reader ae11, 2026-12-23: right)
- [x] CHK004 - Are requirements defined for saving, reopening, applying and undoing a controller-only candidate? [Completeness, Spec §FR-003] (met: FR-003 names read back, check, apply and undo) (reader ae11, 2026-12-23: right)
- [x] CHK005 - Is what the panel shows for a kept controller-only candidate specified in words? [Completeness, Spec §FR-004, Clarifications] (met: FR-004 and clarification 2: "Kept as candidate <id> (changes: controllers)") (reader ae11, 2026-12-23: right)

## Requirement Clarity

- [x] CHK006 - Is "controllers" defined so that bends are included or excluded unambiguously? [Clarity, Clarifications] (met: clarification 2: bends count as controllers) (reader ae11, 2026-12-23: right)
- [x] CHK007 - Is "its text stays available" made concrete (what stays on screen, which controls are on or off)? [Clarity, Spec §FR-005] (met: FR-005 and clarification 1: preview stays, "Not kept (code): reason", Apply off, Cancel on) (reader ae11, 2026-12-23: right)

## Requirement Consistency

- [x] CHK008 - Is the change-kind list the same as MG-4132's, with one source named? [Consistency, Spec Assumptions] (met: Assumptions: the list of MG-4132 FR-002, one list) (reader ae11, 2026-12-23: right)
- [x] CHK009 - Do FR-002 and SC-004 describe the same set of records whose ids must not change? [Consistency, Spec §FR-002, §SC-004] (met: both now say notes-only records and records saved before) (reader ae11, 2026-12-23: right)

## Acceptance Criteria Quality

- [x] CHK010 - Does each acceptance criterion of the ledger (AC-1..3) map to a story with Given/When/Then? [Traceability, Spec US1-US3] (met: AC-1 -> US1, AC-2 -> US2, AC-3 -> US3, each with Given/When/Then) (reader ae11, 2026-12-23: right)
- [x] CHK011 - Is a planted fault named for the controller-only case? [Measurability, Spec §SC-003] (met: SC-003: today's note-only comparison) (reader ae11, 2026-12-23: right)

## Scenario and Edge Case Coverage

- [x] CHK012 - Are mixed changes (notes and controllers) covered? [Coverage, Spec Edge Cases] (met: Edge Cases: notes and controllers kept as today, both named) (reader ae11, 2026-12-23: right)
- [x] CHK013 - Is the case of a refusal other than unchanged (for example a duplicate) covered? [Coverage, Spec US3] (met: US3 uses candidate.duplicate) (reader ae11, 2026-12-23: right)
- [x] CHK014 - Is the id-counter-only change covered? [Edge Case, Spec Edge Cases] (met: Edge Cases: id counter only is unchanged) (reader ae11, 2026-12-23: right)

## Non-Functional (privacy, spend, no resend)

- [x] CHK015 - Is it stated that nothing is sent again by itself after a refusal, and is it measurable? [Non-Functional, Spec §FR-005, §SC-005] (met: FR-005 and SC-005: the request count does not grow) (reader ae11, 2026-12-23: right)
- [x] CHK016 - Is it stated that tests use stand-in replies only, never a real model? [Assumption, Gap] (met: was a gap; added to Assumptions on 12-22 (stand-in replies through the mock transport only)) (reader ae11, 2026-12-23: right)

## Notes

- Reviewer: the lead's rule is that each item is judged against spec, plan and contracts before analyze.
