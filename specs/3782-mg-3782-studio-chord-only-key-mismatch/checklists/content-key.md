# Content and Key Requirements Checklist: MG-3782

**Purpose**: Unit tests for the requirements of the chords-only rule and the declared vs estimated key rows
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is "content" defined so a chords-only song and a truly empty song are told apart? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are the views that use the empty-song rule named? [Completeness, Spec §FR-002, Plan]
- [ ] CHK003 - Are the rows (song plus each section) and their order specified? [Completeness, Spec §FR-003]
- [ ] CHK004 - Is the declared key of a span defined when the song has key changes? [Completeness, Spec §Edge Cases, Data model]

## Requirement Clarity

- [ ] CHK005 - Is the mismatch rule exact (what is compared, how modal scales count)? [Clarity, Spec §FR-006, Assumptions]
- [ ] CHK006 - Is every undefined case listed and does it match what the estimator really reports? [Clarity, Spec §FR-005, Edge Cases]
- [ ] CHK007 - Is the row wording fixed so a test can read it? [Clarity, Spec §Clarifications, Contract]
- [ ] CHK008 - Is "pitched note" defined (which tracks are excluded)? [Clarity, Research R1]

## Requirement Consistency

- [ ] CHK009 - Is the estimate's evidence consistent between spec (notes only) and plan (notes-only mode, default options)? [Consistency, Spec §FR-004, Plan]
- [ ] CHK010 - Do the undefined row and the mismatch flag rules agree (no flag on undefined)? [Consistency, Spec §FR-005, FR-006]

## Acceptance Criteria Quality

- [ ] CHK011 - Are SC-002 and SC-003 measurable on named fixtures (matching song, transposed copy, empty section)? [Measurability, Spec §US2]
- [ ] CHK012 - Are both acceptance tests named with their ledger names? [Traceability, Spec §Input, Plan]

## Edge Cases and Non-Functional

- [ ] CHK013 - Are songs without sections and drum-only sections covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Is the read-only nature of the key rows stated (no song change, no editing control)? [Non-functional, Plan §Constitution Check]
- [ ] CHK015 - Is screen-reader access to the rows addressed? [Accessibility, Spec §Assumptions, Contract]

## Notes

- `/speckit-implement` reads this file; it does not change the markers.
