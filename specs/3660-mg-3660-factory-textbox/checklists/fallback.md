# No-Silent-Fallback and New-Song Requirements Checklist: MG-3660

**Purpose**: Unit tests for the requirements on routing, refusal, explicit offline choice and the start-screen new song
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are both routes (Claude Code and the Claude API) named in the routing requirement? [Completeness, Spec §FR-001]
- [x] CHK002 Is every "not available" cause listed (program missing, not connected, no key, no cap, unpriced, consent declined)? [Completeness, Spec §US2, Clarifications]
- [x] CHK003 Is the refusal's content (code, AI name, reason) specified? [Completeness, Spec §FR-003]
- [x] CHK004 Is the moment a song folder is created specified, and what happens on Close or an invalid reply? [Completeness, Spec §FR-005, US3]

## Requirement Clarity

- [x] CHK005 Is the offline button's label and lifetime defined? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK006 Is "labelled offline" defined with the words the page shows? [Clarity, Spec §FR-004]
- [x] CHK007 Is the folder location and naming rule defined? [Clarity, Assumptions, Clarifications]

## Requirement Consistency

- [x] CHK008 Is the precedence between Claude Code and the Claude API consistent with MG-3655's no-switch rule? [Consistency, Edge Cases]
- [x] CHK009 Is the record-before-display rule consistent with the MG-3659 divergence note? [Consistency, Spec §FR-006, Background]

## Acceptance Criteria Quality

- [x] CHK010 Are the counts of sends, offline jobs and folders stated for each case? [Measurability, Spec §SC-001..SC-003]

## Scenario Coverage

- [x] CHK011 Are the primary (AI available), alternate (no AI), exception (unavailable) and recovery (folder cannot be created) flows all covered? [Coverage]
- [x] CHK012 Is a second Create while the new-song window is open addressed? [Gap, Edge Case]

## Non-Functional

- [x] CHK013 Is the zero-outbound rule for tests stated? [Security, Spec §FR-007, SC-004]
- [x] CHK014 Is the new-song window's accessibility (named controls, keyboard use) addressed? [Gap, Accessibility]

## Notes

- Review 2026-12-17 (autonomous): CHK012 and CHK014 were gaps; FR-008 (one new-song window) and FR-009 (accessible
  names, keyboard, Escape) were added. All 14 items now met.
