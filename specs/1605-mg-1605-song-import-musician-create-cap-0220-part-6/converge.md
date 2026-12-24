# Converge draft (writer): MG-1605 (first look by the group-6 build agent)

Date: 2026-12-23. Commit: the group-6 branch commit that adds this file (feat/group-6-evaluation, from integ/gate-2 50da34ec22).
Outcome (writer's draft; the outside converge after the build decides): converged by reading (no task appended; tasks.md unchanged). Its tasks are runs (T001-T007): nothing built or run
yet. The feature changes no product code (FR-003); the plant is a patch outside the repository:
C:/GIT/MidiGenesis-tmp/spec-handover/planted-1605-one-section.patch (one section over all bars; expected red at
song_open_check.cpp:470 `sections.size() == 3`).

Entry point: studio window File > Import MIDI > file dialog type "MIDI files, with sections and chords estimated from
the notes" (src/gui/mainwindow.cpp:2600-2612 importMidiFileCommand, options.estimate) -> midi::openSong
(src/midi/song_open.cpp:230 estimateImportedForm) -> src/analysis/import_estimate.cpp:219 estimateSections.
Input: an untitled 24-bar MIDI file A B A. Visible result: sections A1 B1 A2 (8 bars each) and estimated chords, with the
import notes "sections estimated" / "chords estimated". Stored: the song with those sections and chords once saved;
without the estimate type: no sections, no chords, no mark.

| Item | Code | Registered test (gate tier, tests/workspace_import.cmake:27) |
|---|---|---|
| FR-001, FR-001a AC-7/AC-8 = AC-3 | data-model.md table (song_open_check.cpp 470-472, 481-482, 485-491, 500-502) | backlog.cap_0220.ac03_import_sections_and_chord_map |
| FR-002 planted fault red then green | patch above | same test (T005, T006, to run) |
| FR-003 no product diff | none on this branch for MG-1605 | `git diff` of this feature: spec folder only |
| FR-004 no-estimate route unchanged | song_open_check.cpp:485-491 | same test |
