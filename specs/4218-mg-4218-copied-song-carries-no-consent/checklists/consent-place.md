# Consent Place Checklist: A copied, restored or archived song carries no provider consent

**Purpose**: Unit tests for the requirements of MG-4218 (place binding, copy ways, notes, old consents, privacy of the
store, fail closed, tests per way)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means a reviewer judged the requirement-quality item met; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 Does the inventory name every way the product can make a second copy of a song folder (folder copy, backup and restore, window restore, archive export and import, unpack into the old folder, move, mgproj)? [Completeness, Spec §Ways] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK002 Is it stated which consents the rule binds (the command line's song grants) and why the window's provider grants are out of scope? [Completeness, Spec §Ways] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK003 Are the two parts of a song place, and what each one tells apart, defined? [Completeness, Spec §FR-001, Clarifications] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK004 Is the outcome of consenting again in a copy defined for both the copy and the original? [Completeness, Spec §FR-005] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK005 Is the result for a song held only in memory defined? [Completeness, Spec §FR-008] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Requirement Clarity

- [x] CHK006 Are the note values and their sentences given exactly, and is it said when no note appears? [Clarity, Spec §FR-004, Clarifications] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK007 Is "a command that may write" defined so a reader can tell which runs tie an old consent to a place? [Clarity, Spec §FR-006, Clarifications] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK008 Is "moved" told apart from "copy" by a rule a tester can apply? [Clarity, Spec §FR-003] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Requirement Consistency

- [x] CHK009 Do the inventory's "after" column, the acceptance scenarios and FR-002/FR-003 agree for C5 (unpacked into the old folder)? [Consistency, Spec §Ways, US2] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK010 Does FR-006 (old consents tied on first writing use) agree with the dry-run and read-only edge case? [Consistency, Spec §FR-006, Edge Cases] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK011 Do the plan's design table and the contract use the same field names (`note`, `place`, `file`)? [Consistency, Plan §Design, Contract] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Acceptance Criteria Quality

- [x] CHK012 Is each success criterion countable (n of n) and tied to named ways? [Measurability, Spec §SC-001..SC-005] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK013 Is the planted fault of AC-1 (today's copy keeps the consent) part of the acceptance? [Acceptance, Spec §SC-001, Ledger AC-1] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Scenario and Edge Case Coverage

- [x] CHK014 Are save, autosave, crash recovery and reopening covered as ways that must keep the consent? [Coverage, Spec §US4, FR-007] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK015 Is the failure to read a folder song's place covered, with the outcome stated as no consent? [Edge Case, Spec §FR-009] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK016 Is the limitation for copies made before this change stated, including where the person is told? [Edge Case, Spec §Edge Cases, FR-010] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK017 Is a tool that replaces the database file (sync tools) covered? [Edge Case, Spec §Edge Cases] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Non-Functional (privacy, safety)

- [x] CHK018 Does the spec forbid storing the folder path or any personal path in the consent store? [Privacy, Spec §FR-001, SC-005] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK019 Is a refused provider call required to send and reserve nothing? [Safety, Spec §FR-004, SC-002] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK020 Is the page update (docs/cli/README.md) a requirement with stated content? [Completeness, Spec §FR-010] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Dependencies and Assumptions

- [x] CHK021 Is the assumption that the database file is written in place backed by a named check of its writers? [Assumption, Plan §Research R1] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK022 Is the assumption that the window's restore and import use the same functions as the command line stated with its consequence for the tests? [Assumption, Spec §Assumptions] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Reader round 3 (2026-12-23)

- [x] CHK023 Is a place that cannot be read told apart from a song that has no place, with the outcome of each? [Clarity, Spec §FR-008, FR-013, Edge Cases] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK024 Does the contract list every field and code the spec and the page name (`note_text`, `place_file`, `place_file_text`, `ws.consent.place_required`)? [Consistency, Contract, Spec §FR-008, FR-012] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK025 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-010] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Notes

- `/speckit-implement` reads checklist state but never changes the markers; an independent reader ticks them.
