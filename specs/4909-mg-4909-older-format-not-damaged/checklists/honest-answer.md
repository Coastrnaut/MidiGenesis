# Honest Answer Checklist: A healthy song of an older format is not called damaged

**Purpose**: Review whether the requirements for the older-format answer, the damage check and the unchanged files are complete, clear and measurable
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This checklist is reviewer-owned. `[x]` means that the reviewer found the requirements-quality criterion satisfied; it does not mean that implementation work is complete.

## Requirement Completeness

- [x] CHK001 Are the exact words of the older-format answer specified for both commands? [Completeness, Spec §FR-001, New wording]
- [x] CHK002 Are all parts of the file that the check covers listed, and the part it does not cover named? [Completeness, Spec §FR-004, Known limit]
- [x] CHK003 Is it specified where the person reads that the history was not checked? [Completeness, Spec §US1 scenario 4]

## Requirement Clarity

- [x] CHK004 Is the exit code of each case (older, damaged, newer, saving stopped for another reason) unambiguous? [Clarity, Spec §FR-001, §FR-004, §FR-005]
- [x] CHK005 Is "older format" defined so that a reader can tell it from a file without a format and from a newer one? [Clarity, Key Entities]

## Requirement Consistency

- [x] CHK006 Do the requirements for `health` and `validate` agree for the same song? [Consistency, Spec §FR-001, §FR-005]
- [x] CHK007 Is the claim "not damaged" consistent with the stated limit about the history? [Consistency, Spec §FR-004, Known limit]

## Acceptance Criteria Quality

- [x] CHK008 Can "nothing is written into the folder" be measured, and are the allowed helper files named? [Measurability, Spec §FR-003, §SC-002, Assumptions]
- [x] CHK009 Are the planted damages that must still exit 5 listed for current and older formats? [Measurability, Spec §US2, §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK010 Are requirements defined for an older song that is open elsewhere, short of space or cannot be opened at all? [Coverage, Edge Cases]
- [x] CHK011 Is the way the test songs were made, and its difference from files of old programs, documented as an assumption? [Assumption, Assumptions]

## Notes

- Ticked by hand on 2026-12-29 from the outside reader's written report (a23c, closeout/reads-g18-group4.md: items read at da567d882a, the
  changed sentences at d1defdcee4).
- `/speckit-implement` reads checklist state but does not modify markers.
