# Requirements review checklist: CLI contract, refusals, privacy and testability (MG-1516)

**Purpose**: Unit tests for the requirements of this feature (spec, plan, contract) before tasks
**Created**: 2026-12-18

`[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement quality

- [x] CHK001 - Is the set of deletable files defined exactly (place, kind, exclusions)? [Completeness, Spec §FR-002]
- [x] CHK002 - Is "space available" defined (which disk, which figure, when read)? [Clarity, Spec §FR-003]
- [x] CHK003 - Is the MiB unit of the text line defined? [Clarity, Spec §FR-004]
- [x] CHK004 - Is the behaviour defined when the reuse list does not exist yet? [Edge Case, Gap]
- [x] CHK005 - Are dry-run semantics stated for every report field, including the space available? [Clarity, Spec §Scenario 3]
- [x] CHK006 - Are refusals defined so nothing is deleted on unreadable inputs? [Exception Flow, Spec §FR-005]
- [x] CHK007 - Is the assumption about other writers during a cleanup documented? [Assumption, Gap]
- [x] CHK008 - Are offline requirements stated? [Non-Functional, Spec §FR-006]
- [x] CHK009 - Are the success criteria measurable (kept bytes, freed sum, space > 0)? [Measurability, Spec §SC-001..003]

## Notes

- `/speckit-implement` reads this state; it does not change the markers.
