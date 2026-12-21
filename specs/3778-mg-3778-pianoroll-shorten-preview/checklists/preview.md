# Preview Requirements Checklist: Shorten a song with a preview

**Purpose**: Unit tests for the preview-before-change, peak protection, refusal and listing requirements of MG-3778
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is it required that the preview changes nothing in the song? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the order in which sections are chosen for removal fully defined? [Completeness, Spec §FR-002]
- [x] CHK003 - Are all items of the list (bars, sections, tracks with role and count, lengths) specified? [Completeness, Spec §FR-003, FR-004]
- [x] CHK004 - Is the default peak defined, including ties? [Completeness, Spec §FR-001]

## Requirement Clarity

- [x] CHK005 - Is the bar numbering of the list (original song, 1-based, inclusive) and the merging of adjacent ranges stated? [Clarity, Spec §FR-003]
- [x] CHK006 - Is "keeps the peak" defined measurably (bars count and notes)? [Clarity, Spec §FR-006]
- [x] CHK007 - Is the song's length in bars defined? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK008 - Are the refusal codes consistent between Edge Cases and FR-007? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [x] CHK009 - Are SC-001..SC-004 objectively checkable (byte-identical, counts)? [Measurability, Spec §SC]

## Scenario Coverage

- [x] CHK010 - Is the stale case (song changed after the preview) covered? [Coverage, Spec §FR-005]
- [x] CHK011 - Is the unreachable-target case covered, with the shortest reachable length named? [Coverage, Spec §Acceptance 4]
- [x] CHK012 - Is the case where the result is shorter than the target covered? [Coverage, Spec §Edge Cases]

## Edge Case Coverage

- [x] CHK013 - Are locked sections and section-editing refusals covered? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is behaviour defined in the inspector when the song changes between Preview and Accept? [Edge Case, Gap]

## Non-Functional Requirements

- [x] CHK015 - Is the list required to be readable by screen readers? [Accessibility, Spec §Clarifications]
- [x] CHK016 - Is Accept required to be unavailable until a preview is shown? [Safety, Spec §FR-008]

## Dependencies & Assumptions

- [x] CHK017 - Is the reuse of the section delete (and its meter rule) stated? [Assumption, Spec §Assumptions]
