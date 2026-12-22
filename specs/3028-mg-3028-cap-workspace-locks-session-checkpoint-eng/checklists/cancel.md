# Cancel Stop Requirements Checklist (MG-3028)

**Purpose**: Unit tests for the requirements of the cancel stop record
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation.

## Cancel semantics

- [x] CHK001 - Is it defined when the cancel takes effect (before the next part) and what happens to a part already in flight? [Clarity, Spec §FR-001, Edge Cases]
- [x] CHK002 - Is it defined how the caller requests a cancel, and that callers not asking keep today's behaviour? [Completeness, Clarifications]
- [x] CHK003 - Is the cancel during the review stage (every part already written) addressed? [Edge Case, Spec §Edge Cases, FR-004]
- [x] CHK004 - Is the order of the cancel and time-limit checks, and the record when both refuse parts, defined? [Consistency, Spec §Edge Cases]

## Playable and missing

- [x] CHK005 - Is "last playable section" defined by a stated completeness rule and its absence case? [Clarity, Spec §FR-003, US1]
- [x] CHK006 - Is "missing coverage" defined (which parts, which fields, which order)? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK007 - Is it stated how parts refused for other reasons are treated? [Consistency, Clarifications]

## Invariance and safety

- [x] CHK008 - Is byte-identity required for reports without a cancel, time stops included? [Completeness, Spec §FR-005]
- [x] CHK009 - Is "nothing is resent" and "main never changes" stated? [Completeness, Spec §FR-004, Edge Cases]
- [x] CHK010 - Is the review-skip note after a cancel defined? [Clarity, Spec §FR-004]

## Acceptance criteria

- [x] CHK011 - Does each half of the sentence have a planted false record the oracle must reject? [Measurability, Spec §SC-003]
- [x] CHK012 - Are the planted scenario's sections and parts named so the expected record is fixed? [Measurability, Spec §SC-001]
