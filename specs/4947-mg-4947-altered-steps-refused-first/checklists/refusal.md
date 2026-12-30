# Refusal Checklist: A song with an altered upgrade record is refused before anything in it changes

**Purpose**: Review whether the requirements for the refusal are complete, clear and measurable
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This checklist is reviewer-owned. `[x]` means that the reviewer found the requirements-quality criterion satisfied; it does not mean that implementation work is complete.

## Requirement Completeness

- [x] CHK001 Do the requirements cover every way that opens a song for writing? [Completeness, Spec §FR-001, §FR-004]
- [x] CHK002 Are the exact words of the new refusal given? [Completeness, New wording]

## Requirement Clarity

- [x] CHK003 Is it defined what counts as an altered record? [Clarity, Edge Cases]
- [x] CHK004 Is it clear which files may and may not change through a refused open? [Clarity, Spec §FR-002, Assumptions]

## Requirement Consistency

- [x] CHK005 Do the command line's and the studio's refusal agree about what is said and what stays unchanged? [Consistency, Spec §US1, §US2, contracts/refusal.md]

## Acceptance Criteria Quality

- [x] CHK006 Can "nothing was changed" be measured? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK007 Are the way back to a usable song and the unreadable record specified? [Coverage, Recovery, Spec §US1, Edge Cases]
- [x] CHK008 Is the line to MG-4961 (every other damage) drawn clearly? [Boundary, Assumptions]

## Notes

- Ticked by hand on 2026-12-29 from the outside reader's written report (a23c, closeout/reads-g18-group4.md: items read at da567d882a, the
  changed sentences at d1defdcee4).
- `/speckit-implement` reads checklist state but does not modify markers.
