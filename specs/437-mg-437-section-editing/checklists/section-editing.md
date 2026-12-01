# Section Editing Requirements Quality Checklist: MG-437 Section editing

**Purpose**: Reviewer-owned audit of the quality of the MG-437 requirements (preview then transactional commit, locked content preserved, lock/revision invariants, durability, human control, privacy, keyboard access, evidence).
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation is done.
Generated unchecked; checkbox state belongs to the lead reviewer. `/speckit-implement` reads, never edits, these markers.
Defaults used (no interactive answers): depth standard, audience PR reviewer, focus preview/commit and locks.

## Requirement Completeness

- [x] CHK001 - Are all four operations defined with their inputs (section, destination, length, split offset) and valid ranges? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the content covered by the note policy stated (notes and track controller events) and by the harmony policy (chords and key changes)? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the contents of the preview summary listed completely enough for the musician to decide before commit? [Completeness, Spec §FR-004]
- [x] CHK004 - Is the treatment of tempo changes and meter changes inside the affected range specified? [Completeness, Spec §Edge Cases]
- [x] CHK005 - Is the fate of section attributes (label, type, energy, tension, lock) under duplicate and split specified? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [x] CHK006 - Is "belongs to a section" defined unambiguously for notes that sound past the section end? [Clarity, Spec §FR-003]
- [x] CHK007 - Is the shortening rule for material crossing removed bars defined precisely (shortened by the overlap)? [Clarity, Spec §User Story 4]
- [x] CHK008 - Is "stale" defined by a concrete comparison rather than by time or user action? [Clarity, Spec §FR-005, Clarifications]
- [x] CHK009 - Is the move destination ("before another section or to the end") unambiguous when sections have gaps? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK010 - Is the ownership rule consistent with the existing selective regeneration rule (onset inside the region)? [Consistency, Spec §FR-003]
- [x] CHK011 - Are the lock rules consistent with the markers-only policy scenario (a locked track does not block an edit that leaves notes in place)? [Consistency, Spec §FR-006, User Story 2]
- [x] CHK012 - Is "one undo step" consistent with the MG-327 durable revision seam described in the dependency note? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK013 - Is "preview equals commit" measurable as an exact comparison of songs? [Measurability, Spec §SC-001]
- [x] CHK014 - Is "locked content preserved" measurable as byte-identical song after a refusal? [Measurability, Spec §SC-002]
- [x] CHK015 - Is "outside the affected range unchanged" defined with an explicit range boundary? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK016 - Are error states listed for invalid index, destination, size, split point and overlapping sections? [Coverage, Spec §Edge Cases]
- [x] CHK017 - Are requirements defined for an edit refused because of several locked items at once (all reported, nothing applied)? [Coverage, Clarifications]
- [x] CHK018 - Is the behaviour defined when the song changes while a preview is shown (invalidation, commit disabled)? [Coverage, Spec §User Story 1]
- [x] CHK019 - Are duplicated notes' identity and lock state specified? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK020 - Are offline/no-network and no-GUI requirements stated for the computation? [Non-Functional, Spec §FR-008]
- [x] CHK021 - Are keyboard access and accessible names required for every panel control and the summary text? [Accessibility, Spec §FR-009, SC-005]
- [x] CHK022 - Is durability defined (committed edits persist via the document save/journal; previews never persisted)? [Durability, Spec §FR-005]
- [x] CHK023 - Is a performance expectation stated for previewing on a large song? [Gap, Plan §Technical Context]
- [x] CHK024 - Is it stated that no private or provider data is involved (privacy surface none)? [Privacy, Gap]

## Dependencies and Assumptions

- [x] CHK025 - Are the dependency on MG-436 and the read-only nature of the timeline documented? [Dependency, Spec §Dependency]
- [x] CHK026 - Are the non-goals (regeneration, drag gestures, docking) explicit? [Scope, Spec §Assumptions]
- [x] CHK027 - Is the uniform-meter assumption justified and its failure mode user-visible? [Assumption, Research §R2]

## Notes

- Items left unchecked for the lead's review (worktree agent rule).
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; preview-then-commit section edits, two-step track removal, version-checked chord references, read-only motif relations and target-only energy edits cross-checked against tests.
