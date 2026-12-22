# Candidates Checklist: A paid AI edit that changes only controllers or bends can be kept and applied

**Purpose**: Requirement quality for keeping paid replies, the unchanged rule, record ids and no resend
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.
`/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [ ] CHK001 - Is the exact condition for `candidate.unchanged` stated, including what is left out of the comparison? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK002 - Are the refusal words for an unchanged result specified? [Completeness, Spec §FR-001]
- [ ] CHK003 - Is it specified which records carry the whole-result hash and which keep today's text? [Completeness, Spec §FR-002]
- [ ] CHK004 - Are requirements defined for saving, reopening, applying and undoing a controller-only candidate? [Completeness, Spec §FR-003]
- [ ] CHK005 - Is what the panel shows for a kept controller-only candidate specified in words? [Completeness, Spec §FR-004, Clarifications]

## Requirement Clarity

- [ ] CHK006 - Is "controllers" defined so that bends are included or excluded unambiguously? [Clarity, Clarifications]
- [ ] CHK007 - Is "its text stays available" made concrete (what stays on screen, which controls are on or off)? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK008 - Is the change-kind list the same as MG-4132's, with one source named? [Consistency, Spec Assumptions]
- [ ] CHK009 - Do FR-002 and SC-004 describe the same set of records whose ids must not change? [Consistency, Spec §FR-002, §SC-004]

## Acceptance Criteria Quality

- [ ] CHK010 - Does each acceptance criterion of the ledger (AC-1..3) map to a story with Given/When/Then? [Traceability, Spec US1-US3]
- [ ] CHK011 - Is a planted fault named for the controller-only case? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are mixed changes (notes and controllers) covered? [Coverage, Spec Edge Cases]
- [ ] CHK013 - Is the case of a refusal other than unchanged (for example a duplicate) covered? [Coverage, Spec US3]
- [ ] CHK014 - Is the id-counter-only change covered? [Edge Case, Spec Edge Cases]

## Non-Functional (privacy, spend, no resend)

- [ ] CHK015 - Is it stated that nothing is sent again by itself after a refusal, and is it measurable? [Non-Functional, Spec §FR-005, §SC-005]
- [ ] CHK016 - Is it stated that tests use stand-in replies only, never a real model? [Assumption, Gap]

## Notes

- Reviewer: the lead's rule is that each item is judged against spec, plan and contracts before analyze.
