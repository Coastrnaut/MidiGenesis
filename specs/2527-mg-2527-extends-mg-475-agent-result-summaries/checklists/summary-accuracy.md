# Summary Accuracy Checklist: MG-2527 result summary context

**Purpose**: Requirements-quality review of how the summary quotes the person's notes and earlier decisions
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Is the source of the note (which annotation version, which field) specified? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the behaviour for a cleared or missing annotation specified? [Completeness, Spec §FR-001]
- [x] CHK003 - Are the fields shown for each earlier decision (choice, reason, time) listed? [Completeness, Spec §FR-003]
- [x] CHK004 - Is the behaviour defined when a rebased original has no decision? [Edge Case, Spec §Edge Cases]
- [x] CHK005 - Is reporting of a damaged annotation record specified? [Exception Flow, Spec §FR-007]

## Requirement Clarity

- [x] CHK006 - Are the accepted written forms of a bar marker defined without ambiguity? [Clarity, Spec §FR-002, Clarifications]
- [x] CHK007 - Are invalid ranges (backwards, too wide) given an exact rule? [Clarity, Spec §Edge Cases]
- [x] CHK008 - Is "earlier decision" defined (which decisions, which order)? [Clarity, Spec §Clarifications]
- [x] CHK009 - Is how far back the superseded-original context reaches defined? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK010 - Do the requirements keep MG-475's outcome precedence and counts unchanged while adding context? [Consistency, Spec §FR-006]
- [x] CHK011 - Is byte-identity of MG-475 text for lines without new context stated and testable? [Consistency, Spec §FR-005, SC-004]

## Acceptance Criteria Quality

- [x] CHK012 - Are both acceptance tests tied to a planted fault that must make them fail? [Measurability, Spec §SC-003]
- [x] CHK013 - Is "no invented reason" measurable ("no reason recorded" for empty rationales)? [Measurability, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK014 - Is it stated that building the summary stores nothing and contacts no provider? [Non-Functional, Spec §NFR-001]
- [x] CHK015 - Is the note quoted verbatim with no paraphrase, stripping or renumbering? [Non-Functional, Spec §FR-001, FR-002]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
