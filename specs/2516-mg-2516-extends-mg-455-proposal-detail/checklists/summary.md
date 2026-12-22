# Summary Check Requirements Quality Checklist: MG-2516

**Purpose**: Unit tests for the requirements of marking unsupported change summaries
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the support rule stated for findings with and without a track? [Completeness, Spec §FR-002]
- [ ] CHK002 - Are the bars a long note sounds in defined? [Completeness, Spec §Clarifications]
- [ ] CHK003 - Is support from a modified note defined for both its old and new place? [Completeness, Spec §Edge Cases]
- [ ] CHK004 - Is the whole-summary rule for a result with no changed notes stated? [Completeness, Spec §FR-004]
- [ ] CHK005 - Is the summary-only (no findings) case stated? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [ ] CHK006 - Is the reason wording given exactly for both reason kinds? [Clarity, Spec §FR-003]
- [ ] CHK007 - Is the marked text wording given exactly (finding note, count line, whole-summary line)? [Clarity, Spec §Clarifications]
- [ ] CHK008 - Is track matching (exact) stated? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK009 - Do FR-005 and User Story 2 agree on byte identity when nothing is unsupported? [Consistency]
- [ ] CHK010 - Is the read-only rule consistent between FR-006 and SC-003? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK011 - Are the fixture counts of supported and unsupported findings stated? [Measurability, Spec §SC-001]
- [ ] CHK012 - Is a planted fault named whose catch can be measured? [Measurability, Spec §SC-004]

## Non-Functional and Honesty

- [ ] CHK013 - Is it stated that the mark compares the summary with the notes and does not judge the music? [Honesty, Spec §FR-007]
- [ ] CHK014 - Is it stated that no provider call or metric is added? [Non-Functional, Spec §FR-006]

## Dependencies and Assumptions

- [ ] CHK015 - Is the studio panel display proposed as a split, with the reason? [Assumption, Spec §Assumptions]
- [ ] CHK016 - Is the exclusion of free-text parsing stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
