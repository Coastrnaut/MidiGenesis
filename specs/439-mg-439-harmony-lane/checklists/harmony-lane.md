# Harmony Lane Requirements Quality Checklist: MG-439 Harmony lane

**Purpose**: Reviewer-owned audit of the MG-439 requirements: no stale chord references, enforced locking and preview, bar alignment, durability, human control, keyboard access and evidence.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion satisfied. It does not mean the implementation is done.
The items were generated unchecked because checkbox state belongs to the lead reviewer. `/speckit-implement` reads these markers and never edits them.
Defaults: standard depth, a PR reviewer as the audience, and a focus on references, locks and preview.

## Requirement Completeness

- [x] CHK001 - Are all fields the lane shows per chord and per key change listed? [Completeness, Spec §FR-001, FR-002]
- [x] CHK002 - Are all edit kinds listed, with their inputs? [Completeness, Spec §FR-004]
- [x] CHK003 - Is the content of the preview (result, summary, authorized region) specified? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK004 - Is "stale reference" defined by concrete comparisons? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK005 - Is "aligned to bars" defined (bar and beat from the time map, beat = the meter's unit)? [Clarity, Spec §FR-001, Clarifications]
- [x] CHK006 - Is the overlap rule for edits unambiguous? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK007 - Is the Roman numeral rule consistent with the existing MG-111 chord edit? [Consistency, Spec §Assumptions]
- [x] CHK008 - Are the lock rules consistent with MG-437 and MG-438 (locks fail closed, unlocking allowed)? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [x] CHK009 - Is the lane correctness measurable against an independent computation? [Measurability, Spec §SC-001]
- [x] CHK010 - Is "no other change" measurable as byte identity of notes, tracks, sections and tempo? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are the empty harmony, invalid symbol, invalid key and same-bar key replacement cases covered? [Coverage, Spec §Edge Cases]
- [x] CHK012 - Are stale cases (delete, move, re-symbol, unrelated change) all covered? [Coverage, Spec §User Story 3]
- [x] CHK013 - Is the meter change inside the harmony covered for position display? [Coverage, Spec §User Story 1]

## Non-Functional Requirements

- [x] CHK014 - Are no-network and no-GUI requirements stated? [Non-Functional, Spec §FR-008]
- [x] CHK015 - Are a screen-reader-readable lane and keyboard access required? [Accessibility, Spec §FR-009]
- [x] CHK016 - Is it stated that no provider or personal data is involved? [Privacy, Gap]

## Dependencies and Assumptions

- [x] CHK017 - Are the MG-327 seam and the read-model nature of the lane documented? [Dependency, Spec §Dependency]
- [x] CHK018 - Are the non-goals (re-harmonisation, regeneration, timeline drawing, docking) explicit? [Scope, Spec §Assumptions]

## Notes

- Items left unchecked for the lead's review (worktree agent rule).
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; preview-then-commit section edits, two-step track removal, version-checked chord references, read-only motif relations and target-only energy edits cross-checked against tests.
