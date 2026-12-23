# Damaged-Song Guard Requirements Checklist: MG-4049

**Purpose**: Requirements quality of the studio's damaged-song guard
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement-quality criterion met. `/speckit-implement` reads these markers; it does not change them.

## Requirement Completeness

- [x] CHK001 Is "store nothing into a damaged song" stated for every write the open makes, not only edits? [Completeness, Spec §FR-002; research R1]
- [x] CHK002 Is byte identity of the database file required from before the open to after close? [Completeness, Spec §FR-004, §SC-001]
- [x] CHK003 Is the edit refusal required to say why (the damage)? [Completeness, Spec §FR-003; data-model Edit refusal]
- [x] CHK004 Are all three ways on named, with where the person finds them? [Completeness, Spec §Clarifications, §FR-002; data-model]
- [x] CHK005 Is the damaged newest version case specified (what is shown, what is named)? [Completeness, Spec §US2, §FR-005]

## Requirement Clarity

- [x] CHK006 Is "not slowed on the UI thread" given a checkable meaning? [Clarity, Spec §Clarifications, §FR-007]
- [x] CHK007 Is "damage" defined by one report (the same one the command line uses)? [Clarity, Spec §FR-001]
- [x] CHK008 Is the notice text fixed, including the count of further problems? [Clarity, Spec §Clarifications; data-model]

## Requirement Consistency

- [x] CHK009 Do the contract's rows agree with FR-002..FR-006? [Consistency, contracts/damaged-song-open.md]
- [x] CHK010 Is the studio's rule consistent with MG-4113 (whole history at open, write-time check later)? [Consistency, Spec §Clarifications; research R4]

## Acceptance Criteria Quality

- [x] CHK011 Are SC-001..003 countable (1 notice, 0 versions stored, equal bytes, 1 version stored when intact)? [Measurability, Spec §SC]
- [x] CHK012 Is the planted fault named, with the test that must fail? [Acceptance, Spec §FR-008; quickstart]

## Scenario Coverage

- [x] CHK013 Is the intact-song path required to behave as before? [Coverage, Spec §US3, §FR-006]
- [x] CHK014 Are the check-cannot-run, held-by-another-instance, cancel and new-folder cases specified? [Coverage, Spec §Edge Cases; contract]
- [x] CHK015 Is the recovery-copy path required to leave the song folder unchanged? [Coverage, Spec §US1 scenario 4]

## Non-Functional, Dependencies, Assumptions

- [x] CHK016 Is the Qt-free boundary for the new bridge function stated? [Constitution, plan Constitution Check]
- [x] CHK017 Is the shared-file constraint (document.cpp, mainwindow) recorded with how it is met? [Dependency, plan Constraints]
- [x] CHK018 Is the dependency on MG-564 and the reuse of existing restore/recovery actions recorded? [Dependency, Spec §Input, §Assumptions]
- [x] CHK019 Is the person's-way test required (window offscreen, a damaged folder the test makes)? [Coverage, Spec §FR-008; plan Testing]
- [x] CHK020 Which public page names this behaviour, and does it change with this feature? (open: added by the record builder, PM rule of 2026-12-23; a reader answers it) -> page missing, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 23: no studio guide named the read-only opening; the reader's paragraph is added to docs/guides/professional.md "Recovery"; open until a reader has seen it (second look, reader GG A5 at 63b4f22ff5, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: page right, the paragraph untrue for a song an older version wrote (document.cpp:1336, oldDamagedRefusal); GG's sentence added; open for a further look) -> right on the look at the applied correction, reader GG at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: professional.md Recovery

## Notes

- Reviewed 2026-12-22 against spec, plan, data model and contract; 19/19 met.
