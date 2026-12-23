# Review Requirements Quality Checklist: MG-2938

**Purpose**: Validate the requirements of the draft album review
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality criterion met, not that work is built.
`/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [x] CHK001 - Are "draft", "album identity" and "main" defined? [Completeness, Spec §intro]
- [x] CHK002 - Are the fields a review must show (order, branch, song version, pairs) all named? [Completeness, Spec §FR-001]
- [x] CHK003 - Is the "nothing promoted" requirement tied to a measurable observable (main's head)? [Completeness, Spec §FR-004, Clarifications Q1]

## Requirement Clarity

- [x] CHK004 - Is "pairs in album order" defined precisely (a before b, i-major order, measured tracks only)? [Clarity, Clarifications Q4]
- [x] CHK005 - Is the pair count rule stated (n(n-1)/2 for n measured tracks)? [Clarity, Spec §FR-001]
- [x] CHK006 - Is it stated how the two drafts come to differ (seeds) and what must differ (branches)? [Clarity, Clarifications Q2, Spec §FR-003]

## Requirement Consistency

- [x] CHK007 - Are the orders from duplicates and from check required to agree? [Consistency, Spec §FR-002]

## Acceptance Criteria Quality

- [x] CHK008 - Are the success criteria countable? [Measurability, Spec §SC-001..SC-004]
- [x] CHK009 - Is each planted mismatch named with the comparison that must reject it? [Acceptance Criteria, Clarifications Q5]

## Scenario and Edge Case Coverage

- [x] CHK010 - Are unknown tokens, tracks without a song version and the no-option default covered? [Edge Case, Spec §Edge Cases]

## Non-Functional and Dependencies

- [x] CHK011 - Are offline provider, 0 USD and no product change stated? [Non-Functional, Spec §FR-007]
- [x] CHK012 - Are the brief, stop rule, seeds and clock the test depends on stated? [Dependency, Spec §Assumptions]
