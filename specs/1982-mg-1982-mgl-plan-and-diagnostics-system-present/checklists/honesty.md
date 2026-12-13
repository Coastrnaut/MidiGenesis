# Requirements Quality Checklist: flags and reports

**Created**: 2026-12-12 | **Feature**: [spec.md](../spec.md)

A tick means that the requirement is written well enough. It says nothing about the code.

- [x] CHK001 - Is "no notes" defined for a section with a held note? [Clarity, Spec §Clarifications] - Yes, a sounding note counts.
- [x] CHK002 - Is it said which flags change a count? [Completeness, Spec §Clarifications] - Three do, one does not.
- [x] CHK003 - Is it clear that nothing is refused or thrown away? [Consistency, Spec §FR-002, §Clarifications] - Yes.
- [x] CHK004 - Are all places named where user and AI see the flags? [Coverage, Spec §FR-003] - Yes, by command and tool name.
- [x] CHK005 - Is the interval list of a harmonic overlap given? [Measurability, Spec §Clarifications] - Eight numbers.
- [x] CHK006 - Is it said what happens with wishes that cannot be checked? [Ambiguity, Spec §FR-007] - "Not checked".
- [x] CHK007 - Is the effect on old records stated? [Dependency, Spec §FR-011] - Bytes stay, old records read.
- [x] CHK008 - Is it excluded that a missing flag reads as praise? [Assumption, Spec §FR-005] - Yes.
- [x] CHK009 - Is the privacy and cost side stated? [Completeness, Spec §FR-012] - No additional request.
