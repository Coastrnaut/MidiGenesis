# Boundary Report Requirements Quality Checklist: MG-1422 part 2

**Purpose**: Unit tests for the requirements of the boundary report, its proposals and the play range
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Are the members of a declared boundary entry (bar, sections either side, the six measures, novelty) all listed? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the proposal rule fully stated (local maximum, threshold, distance from declared boundaries)? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the play range bounds stated for the default and for any `around` value? [Completeness, Spec §FR-003]
- [x] CHK004 - Is the content of the excerpt (which notes, where time 0 lies, tempo and metre) defined? [Completeness, Spec §FR-004]
- [x] CHK005 - Are the command's error outcomes listed (no album, unknown track, no song, bad selection, bad around, output refusals)? [Completeness, Contract]

## Requirement Clarity

- [x] CHK006 - Is it unambiguous which bar a boundary's novelty is read at? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is "strict local maximum" defined at the ends of the curve? [Clarity, Research]
- [x] CHK008 - Is the numbering of selectable boundaries (declared and proposed in one list) stated? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK009 - Do the spec, data model and contract use the same member names and the same 1-based bar convention? [Consistency]
- [x] CHK010 - Is the default range (bars b-2 to b+1) consistent between FR-003, User Story 2 and research? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [x] CHK011 - Are the three planted faults of the AC (no proposal, proposals only at declared bars, excerpt from bar 1) each named as a rejected case? [Acceptance Criteria, Spec §SC-004]
- [x] CHK012 - Can "seam values equal to the seam report's" be checked objectively? [Measurability, Spec §SC-001]

## Edge Case Coverage

- [x] CHK013 - Are short songs, boundaries near the ends and songs past the analysed bar limit covered? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is the case of a song without sections covered for both declared entries and proposals? [Edge Case, Spec §US1]

## Non-Functional, Dependencies and Constraints

- [x] CHK015 - Is read-only, advisory behaviour stated, with the only write being the excerpt on request? [Spec §FR-005, §FR-006]
- [x] CHK016 - Is it stated that the frozen seam measures and the novelty curve are reused unchanged and no registry row is added? [Assumption, Spec §FR-006]
- [x] CHK017 - Is the studio window part named as a split with the input it needs? [Dependency, Plan §Split]

## Notes

- Items are reviewed against spec.md, plan.md, research.md, data-model.md and the contract before analyze.
- Review 2026-12-22: 17 of 17 met; CHK007 was met after research.md stated the end-point rule.
