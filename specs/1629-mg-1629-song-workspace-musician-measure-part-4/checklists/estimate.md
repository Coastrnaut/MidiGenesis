# Archive Estimate Requirements Checklist: MG-1629

**Purpose**: Unit tests for the requirements on the archive size estimate
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 Are all parts of an archive named for the breakdown? [Completeness, Spec §FR-002] (met: FR-002: content kinds, listening copies, each attached file, archive records)
- [x] CHK002 Is "dominate" defined with a measurable rule and a fallback? [Completeness, Spec §FR-003] (met: FR-003: at least a fifth, at most three; else the largest)

## Requirement Clarity

- [x] CHK003 Is the accuracy of the estimate quantified? [Clarity, Spec §SC-001] (met: SC-001: within 25% of the archive written right after)
- [x] CHK004 Is it stated where the musician gets the estimate (dry run, real export, window)? [Clarity, Clarifications] (met: Clarifications Q1: dry run, real export result, window before the save dialog)

## Requirement Consistency

- [x] CHK005 Do "nothing is written" (FR-001) and "the real export reports the estimate" agree? [Consistency, Spec §FR-001, Clarifications] (met: FR-001 asks without writing; Clarifications: the real export reports the estimate made before writing)
- [x] CHK006 Is the attached-file scenario consistent with what the studio export can attach? [Consistency, Scenario 1, Assumptions] (met: Fixed in review: Assumptions say the studio export attaches none; Scenario 1 wherever files are attached)

## Scenario and Edge Coverage

- [x] CHK007 Are left-out content, the compact form and listening copies off covered? [Coverage, Edge Cases, §FR-004] (met: Edge Cases: transcripts and drafts, compact, copies off; FR-004)
- [x] CHK008 Is an unreadable attached file covered? [Coverage, Edge Cases] (met: Edge Cases: refused with the export's reason)

## Dependencies and Constraints

- [x] CHK009 Is it stated that the archive and its manifest stay unchanged? [Assumption, Spec §FR-005] (met: FR-005 fixed in review: archive bytes and written manifest unchanged)
- [x] CHK010 Are song kinds, offline, no spend, no metric rows and no transcript reads stated? [Assumption] (met: Assumptions: workspace songs, offline, no spend, no metric rows, no transcript content)

## Notes

- `/speckit-implement` reads this state; it never changes the markers.
