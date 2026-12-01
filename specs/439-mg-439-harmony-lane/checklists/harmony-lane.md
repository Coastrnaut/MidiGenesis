# Harmony Lane Requirements Quality Checklist: MG-439 Harmony lane

**Purpose**: Reviewer-owned audit of the MG-439 requirements: no stale chord references, enforced locking and preview, bar alignment, durability, human control, keyboard access and evidence.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion satisfied. It does not mean the implementation is done.
The items were generated unchecked because checkbox state belongs to the lead reviewer. `/speckit-implement` reads these markers and never edits them.
Defaults: standard depth, a PR reviewer as the audience, and a focus on references, locks and preview.

## Requirement Completeness

- [ ] CHK001 - Are all fields the lane shows per chord and per key change listed? [Completeness, Spec §FR-001, FR-002]
- [ ] CHK002 - Are all edit kinds listed, with their inputs? [Completeness, Spec §FR-004]
- [ ] CHK003 - Is the content of the preview (result, summary, authorized region) specified? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK004 - Is "stale reference" defined by concrete comparisons? [Clarity, Spec §FR-003, Clarifications]
- [ ] CHK005 - Is "aligned to bars" defined (bar and beat from the time map, beat = the meter's unit)? [Clarity, Spec §FR-001, Clarifications]
- [ ] CHK006 - Is the overlap rule for edits unambiguous? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK007 - Is the Roman numeral rule consistent with the existing MG-111 chord edit? [Consistency, Spec §Assumptions]
- [ ] CHK008 - Are the lock rules consistent with MG-437 and MG-438 (locks fail closed, unlocking allowed)? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [ ] CHK009 - Is the lane correctness measurable against an independent computation? [Measurability, Spec §SC-001]
- [ ] CHK010 - Is "no other change" measurable as byte identity of notes, tracks, sections and tempo? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Are the empty harmony, invalid symbol, invalid key and same-bar key replacement cases covered? [Coverage, Spec §Edge Cases]
- [ ] CHK012 - Are stale cases (delete, move, re-symbol, unrelated change) all covered? [Coverage, Spec §User Story 3]
- [ ] CHK013 - Is the meter change inside the harmony covered for position display? [Coverage, Spec §User Story 1]

## Non-Functional Requirements

- [ ] CHK014 - Are no-network and no-GUI requirements stated? [Non-Functional, Spec §FR-008]
- [ ] CHK015 - Are a screen-reader-readable lane and keyboard access required? [Accessibility, Spec §FR-009]
- [ ] CHK016 - Is it stated that no provider or personal data is involved? [Privacy, Gap]

## Dependencies and Assumptions

- [ ] CHK017 - Are the MG-327 seam and the read-model nature of the lane documented? [Dependency, Spec §Dependency]
- [ ] CHK018 - Are the non-goals (re-harmonisation, regeneration, timeline drawing, docking) explicit? [Scope, Spec §Assumptions]

## Notes

- Items left unchecked for the lead's review (worktree agent rule).
