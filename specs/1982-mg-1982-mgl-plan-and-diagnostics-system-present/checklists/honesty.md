# Requirements Quality Checklist: flags and reports

**Created**: 2026-12-12 | **Feature**: [spec.md](../spec.md)

A tick means that the requirement is written well enough. It says nothing about the code.

- [x] CHK001 - Is "no notes" defined for a section with a held note? [Clarity, Spec §Clarifications]
- [x] CHK002 - Is it said which flags change a count? [Completeness, Spec §Clarifications]
- [x] CHK003 - Is it clear that nothing is refused or thrown away? [Consistency, Spec §FR-002, §Clarifications]
- [x] CHK004 - Are all places named where user and AI see the flags? [Coverage, Spec §FR-003]
- [x] CHK005 - Is the interval list of a harmonic overlap given? [Measurability, Spec §Clarifications]
- [x] CHK006 - Is it said what happens with wishes that cannot be checked? [Ambiguity, Spec §FR-007]
- [x] CHK007 - Is the effect on old records stated? [Dependency, Spec §FR-011]
- [x] CHK008 - Is it excluded that a missing flag reads as praise? [Assumption, Spec §FR-005]
- [x] CHK009 - Is the privacy and cost side stated? [Completeness, Spec §FR-012]

## Second look (2026-12-13), with amendments 001 to 003

- [x] CHK010 - Is it said with which tempo and metre the length is worked out? [Clarity, Spec §Clarifications]
- [x] CHK011 - Are all results that a row of the list can have named? [Completeness, Spec §FR-007]
- [x] CHK012 - Is "only changes spaces" exact enough to decide each case? [Ambiguity, Spec §Edge Cases]
- [x] CHK013 - Is it said how a statement with a new name is listed after a repair? [Gap, Spec §FR-008]
- [x] CHK014 - Is it said how many flags the context of an AI role holds? [Completeness, Contract §Where]
- [x] CHK015 - Is the place of a flag clear when two sections have the same name? [Clarity, Spec §FR-001]
- [x] CHK016 - Is the effort of the value ranges limited? [Non-Functional, Spec §Edge Cases]
- [x] CHK017 - Do FR-005, FR-012 and FR-013 have an acceptance scenario? [Measurability, Spec §User Scenarios]
- [x] CHK018 - Is the spec free of names that only the code knows? [Clarity, Spec §Role prompts]

Reviewed on 2026-12-13, after all ticks had been taken away. Met as they stand: CHK001 to CHK007, CHK009, CHK014, CHK016. Not met at first and answered in amendment 003: CHK008 (one
description did not say it), CHK010 to CHK013, CHK015, CHK017, CHK018.
