# Export Checklist: The export says when a muted part is written (MG-4195)

**Purpose**: Review the quality of the requirements for naming muted parts on export before implement
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: These items are reviewer-owned. `[x]` means the reviewer judged the requirement well written; it does not
mean the work is done. `/speckit-implement` reads these boxes and never changes them.

## Requirement Completeness

- [x] CHK001 - Is the exact line text given for both states (in the MIDI files, left out)? [Completeness, Spec §FR-002, contracts/muted-part-lines.md] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK002 - Is the count wording given for one note, several notes and no notes? [Completeness, Spec §FR-002] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK003 - Is the place of the lines in each command's output given (after which line)? [Completeness, contracts/muted-part-lines.md] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK004 - Is it stated which stream the lines go to? [Completeness, Spec §Key Entities, Assumptions] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Requirement Clarity

- [x] CHK005 - Is the track number defined as the place in the song, also when earlier parts are left out? [Clarity, Spec §FR-001, Clarifications] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK006 - Is the name a part gets defined when it has no name of its own? [Clarity, Spec §FR-001] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK007 - Is it clear that a part with no notes is not said to play? [Clarity, Spec §FR-002, US1 scenario 2] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK008 - Is "muted" defined as the song's own mute flag, not a silent or empty part? [Clarity, Gap] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Requirement Consistency

- [x] CHK009 - Is the wording the same for `export` and `midi-export`? [Consistency, Spec §FR-001, research.md R1] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK010 - Do the spec, the contract and research.md R3 give the same line text? [Consistency] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK011 - Is the new line consistent with the existing remarks of the bundle (export_report.json `muted_track`, `export_drop:`) and of midi-export (`excluded=N`), with none of them changed? [Consistency, Spec §Input, research.md R2] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Scenario and Edge Case Coverage

- [x] CHK012 - Do the requirements cover which commands and modes print the lines: `export`, `midi-export`, `batch`, and not `midi-export --preview` or a refused export? [Coverage, Spec §Edge Cases, Clarifications] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK013 - Is the case "no part muted" covered, with no `muted_part:` line and every other line unchanged? [Coverage, Spec §FR-004, US1 scenario 3] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK014 - Are several muted parts covered, with their order given? [Coverage, Spec §Edge Cases] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK015 - Is a .mid input to midi-export covered (it has no mute flag)? [Coverage, Spec §Edge Cases] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Acceptance Criteria Quality

- [x] CHK016 - Is "the bytes stay as today" measurable as a byte comparison with the same song unmuted, for every written MIDI file? [Measurability, Spec §SC-002, FR-003] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK017 - Does each AC have a test through the person's own command, with a planted fault that the test must refuse (AC-1 "silent", AC-2 a changed file)? [Acceptance Criteria, quickstart.md] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK018 - Is SC-001's count (exactly two lines, with and without the option) tied to a stated test song? [Measurability, Spec §SC-001, quickstart.md] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Dependencies and Assumptions

- [x] CHK019 - Is leaving the studio's own export commands unchanged stated as a choice of scope? [Assumption, Spec §Assumptions] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK020 - Is it stated that no MGL, schema or file format changes? [Assumption, Spec §Assumptions] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
