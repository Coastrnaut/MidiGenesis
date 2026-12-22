# Rescue Note Requirements Checklist: MG-1624

**Purpose**: Unit tests for the requirements on the rescue note counts, formats, wording and outputs
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 Are all one-version export formats that carry the note named? [Completeness, Spec §FR-001]
- [ ] CHK002 Are the three counts defined, including how shared versions are counted once? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK003 Are all entry points that rescue a song named (workspace command line, studio command family, studio dialogs)? [Completeness, Spec §On main]

## Requirement Clarity

- [ ] CHK004 Is the empty case's wording defined so the note is never silent? [Clarity, Spec §FR-003]
- [ ] CHK005 Is where the note appears (error stream, machine-readable field) defined? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK006 Are the archive's exclusion and the note's pointer to the archive consistent? [Consistency, Spec §FR-002, §FR-004]
- [ ] CHK007 Is "exported bytes unchanged" consistent with adding a note? [Consistency, Spec §FR-005]

## Scenario and Edge Coverage

- [ ] CHK008 Are refused exports and exports of an earlier version covered? [Coverage, Edge Case]
- [ ] CHK009 Is the read-only workspace case covered? [Coverage, Edge Case]

## Dependencies and Constraints

- [ ] CHK010 Are song kinds, the studio split, offline, no spend and no metric rows stated? [Assumption]

## Notes

- `/speckit-implement` reads this state; it never changes the markers.
