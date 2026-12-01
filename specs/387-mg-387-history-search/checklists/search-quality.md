# History Search Requirements Quality Checklist: MG-387 History search

**Purpose**: Reviewer-owned unit tests for the MG-387 requirements (indexed query and stable ordering, regression,
revision invariants, offline, privacy, keyboard access, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation
is complete. `/speckit-implement` reads these markers but never changes them. Depth: standard; audience: lead reviewer.

## Requirement Completeness

- [x] CHK001 - Are all six filter categories (agent, provider, time, instrument, section, decision) each tied to a functional requirement? [Completeness, Spec §FR-001..FR-006]
- [x] CHK002 - Is the meaning of "touched" for instrument and section defined precisely enough to build an oracle? [Completeness, Spec §Clarifications]
- [x] CHK003 - Are requirements defined for versions without recorded attribution (derived metadata)? [Completeness, Spec §Edge Cases]
- [x] CHK004 - Is the default search scope (all branches, archived included) stated? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK005 - Is "stable ordering" defined by a unique key rather than time? [Clarity, Spec §FR-008]
- [x] CHK006 - Is "indexed" defined in observable terms (equality with a full scan, bounded entries examined)? [Clarity, Spec §FR-009]
- [x] CHK007 - Are text-matching rules (case, surrounding spaces) specified for every text filter? [Clarity, Spec §Edge Cases]
- [x] CHK008 - Are instrument value forms (track id, name, program) unambiguous when a name looks like a number? [Ambiguity, Spec §FR-004]

## Requirement Consistency

- [x] CHK009 - Is the "reject" decision filter consistent with rejects creating no version? [Consistency, Spec §FR-006]
- [x] CHK010 - Is the first-parent comparison consistent with MG-377 parent ordering and MG-383 identity diff? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK011 - Are SC-001..SC-004 measurable with stated counts (200 histories, 100%)? [Measurability, Spec §Success Criteria]
- [x] CHK012 - Does every filter category have planted positive and negative acceptance cases? [Coverage, Spec §SC-003]

## Scenario and Edge Coverage

- [x] CHK013 - Are paging requirements (no repeat, no skip) defined including the last page? [Coverage, Spec §FR-008]
- [x] CHK014 - Are invalid queries (reversed window, out-of-range limit, malformed instrument/section) given error codes? [Exception Flow, Spec §Error states]
- [x] CHK015 - Are merge versions and the initial version addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is behavior after a restart (reopen) and after new versions (incremental) required? [Recovery, Spec §User Story 4]

## Non-Functional, Privacy and Human Control

- [x] CHK017 - Is "searching never writes" stated and verifiable on read-only workspaces? [Non-Functional, Spec §FR-010]
- [x] CHK018 - Is the absence of network use and of prompt/transcript indexing stated? [Privacy, Spec §NFR-001, NFR-003]
- [x] CHK019 - Are keyboard access and accessible names for the studio search window required? [Accessibility, Spec §FR-011]
- [x] CHK020 - Is the performance expectation scoped to a reported reference host instead of a universal claim? [Honesty, Spec §NFR-002]
- [x] CHK021 - Are lock and revision invariants unaffected (no edit path, no locks changed) stated? [Regression, Spec §Data ownership]

## Notes

- Generated 2026-12-01 by the feature agent; all items left unchecked for the lead's review.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; automated evidence only; MG-388 implement skill ran after the code was written (noted in its evidence); payload compression deferred
