# Selection Return Checklist: MG-4127

**Purpose**: Unit tests for the requirements of the selection kept on return from a finding
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement written well; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 Is the moment the notes are remembered stated (when a finding is opened)? [Completeness, Spec §FR-001] (met: FR-001: "when a finding is opened", with the view it records)
- [x] CHK002 Is it stated which remembered notes come back (those that still exist and can be edited)? [Completeness, Spec §FR-002] (met: FR-002: remembered notes that still exist and can be edited there)
- [x] CHK003 Is the drop of notes by a change of edited tracks required to be announced? [Completeness, Spec §FR-004] (met: FR-004: the roll announces the new selection after a drop)
- [x] CHK004 Is the restored selection required to reach the shared selection and the inspector? [Completeness, Spec §FR-008] (met: FR-008 and FR-004 name the shared selection and the inspector)
- [x] CHK005 Is it stated that rested views remember no notes? [Completeness, Spec §FR-007] (met: FR-007: rested views remember none)

## Requirement Clarity

- [x] CHK006 Is "the person chose something new" defined without judgement (a held note not among the remembered ones)? [Clarity, Spec §FR-003] (reopened 2026-12-23: FR-003 also says that a note brought back by an earlier step is no new choice; for the reader) -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:88-90, a held note outside the remembered ones, except one an earlier step selected again; both read off the ids
- [x] CHK007 Is "can be edited there" tied to the view returned to rather than to the finding's view? [Clarity, Spec §FR-002] (met: FR-002 "there" = the view gone back to)

## Requirement Consistency

- [x] CHK008 (the repair seen by an independent reader: yes, the clarification, spec.md:22, equals FR-003; C:/GIT/MidiGenesis-tmp/closeout/reads-nightB4.md, block 3, kept as reads-nightB4-fixed-1230b.md, sha256 b6de9111fb, read at cd0451833d) Do FR-003 and the clarification on the changed selection say the same thing? [Consistency, Spec §FR-003, Clarifications] (met: fixed: the clarification bullet now states the FR-003 rule, including the accepted deselect case; reopened 2026-12-23 with FR-003; for the reader) -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): the clarification (:21) had no exception for notes an earlier step back selected again, FR-003 has; clarification repaired, the code agrees (studio_shell.cpp:2496, :2513-2518, `broughtBack`); open for a second look -> second look wrong, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): the clarification kept a new choice without the limit FR-003 now has; "as far as it can still be edited there" added; open for another look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 294): repaired with its sentence; open until a reader has seen the repair
- [x] CHK009 Is FR-006 (view state only) consistent with the new remembered notes (not stored)? [Consistency, Spec §FR-006, Key Entities] (met: Key Entities: remembered notes are view state; FR-006 never stored)

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..004 counted outcomes (2 of 2, 1 of 1, 0 differences, 0 undo steps)? [Measurability, Spec §SC-001..004] (met: SC-001..004 give counts)
- [x] CHK011 Is the planted fault of AC-1 (scope change alone) named in the acceptance? [Acceptance Criteria, Spec §US1 scenario 4, SC-003] (met: US1 scenario 4 and SC-003 name the scope-change-alone build)
- [x] CHK012 Is each acceptance scenario reachable the person's way (the studio window, keys)? [Coverage, Spec §Assumptions] (met: Assumptions: the real studio window offscreen, Enter and Alt+Left)

## Scenario and Edge Case Coverage

- [x] CHK013 Are the deleted note, deleted track, nothing selected, forward-then-back and nested openings covered? [Edge Case, Spec §Edge Cases] (Edge Cases list all five; reopened 2026-12-23: nested openings and the deleted track reworded; for the reader) -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): US1-2 :41-42, deleted track :74-75, nothing selected :68-70, forward and back :71, nested :72-73
- [x] CHK014 Are the cases where nothing is dropped (same track, multi-track) covered? [Coverage, Spec §US2 scenario 2] (met: US2 scenario 2: same track or multi-track, unchanged)

## Non-Functional, Dependencies and Assumptions

- [x] CHK015 Is "no song, undo or redo change" a requirement with a measure? [Completeness, Spec §FR-005, SC-004] (met: FR-005 with SC-004 (0 song changes, 0 undo steps))
- [x] CHK016 Is the MG-4126 dependency (AC-4) stated with how this branch stands toward it? [Dependency, Spec §Assumptions] (met: Assumptions: MG-4126 is recorded as passed and its code 228ab609f4 is in this branch)
- [x] CHK017 Is the out-of-scope part named (other track switches in focus mode still drop notes, only now visibly)? [Scope, Clarifications] (met: Clarifications Q1: other focus-mode switches still drop notes, now announced)
- [x] CHK018 - Which public page names this behaviour, and does it change with this feature? [Docs, Gap] (none: no page under docs/guides or docs/cli names Alt+Left) -> reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right: no page names Alt+Left for the roll
