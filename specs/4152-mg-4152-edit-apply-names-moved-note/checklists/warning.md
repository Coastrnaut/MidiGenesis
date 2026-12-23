# Requirements Quality Checklist: Moved-note warning (MG-4152)

**Purpose**: Unit tests for the requirements of the moved-note warning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Completeness and Clarity

- [x] CHK001 - Is "moved" defined (place or pitch changed) for both op kinds? [Clarity, Spec §FR-001] — Met: FR-001: place or pitch changed, move and transpose.
- [x] CHK002 - Is the exact warning wording for a move given, with the key and bar it names? [Clarity, Spec §FR-002, Story 1] — Met: Story 1 scenario 1 and contracts/edit-apply.md give the full text with key and bar.
- [x] CHK003 - Is it stated that the warning never refuses or changes the edit? [Completeness, Spec §FR-003] — Met: FR-003: notes written as asked, never refused.

## Consistency

- [x] CHK004 - Is the transpose wording stated as unchanged, consistent with MG-2279's acceptance? [Consistency, Spec §FR-002, SC-002] — Met: FR-002 and SC-002 keep "transposing moves" and MG-2279's test.

## Acceptance Criteria Quality

- [x] CHK005 - Are the planted song (key change at bar 2, F in bar 1, delta one bar) and the counts (1 and 0) stated? [Measurability, Spec §SC-001] — Met: Story 1 Independent Test and SC-001: 1 and 0.

## Coverage

- [x] CHK006 - Are drums, songs without a key and notes already outside the key covered? [Edge Case, Spec §Edge Cases] — Met: Edge Cases list all three.
- [x] CHK007 - Is the window path stated as in or out of scope? [Scope, Clarifications] — Met: Clarification 2: command line only; the window is out of this id.
- [x] CHK008 - Is a move that also changes pitch counted once? [Edge Case, Spec §Edge Cases] — Met: Edge Cases: counted once.
