# Tasks: Record with a count-in (MG-1573)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/count-in.md](contracts/count-in.md)

**Tests**: requested by the ledger acceptance (`backlog.cap_0204.ac01_record_with_count_in`).

## Phase 1: Setup

- [X] T001 Confirm the reuse points: TakeCapture/takeToNotes in include/midigenesis/midi/recording.h, MidiOutputService::play in include/midigenesis/qt/midi_devices.h, compositionToSmf in include/midigenesis/midi/smf.h (read only)

## Phase 2: Foundational (Qt-free)

- [X] T002 Add include/midigenesis/midi/count_in.h and src/midi/count_in.cpp: CountInSettings ("bars 0..2 (default 0), drums (default false)"), CountInPlan, countInPlan (refusal record.count_in for bars outside 0..2)
- [X] T003 Add `TakeCapture::start(originMs, BeforeOrigin)` with AtOrigin (default, unchanged) and Drop in include/midigenesis/midi/recording.h and src/midi/recording.cpp

## Phase 3: User Story 1 - count in, then record (P1)

- [X] T004 [US1] Write tests/core_standalone/record_count_in_check.cpp: plan clicks/drums (4/4 and 3/4, 120 BPM), capture drops count-in notes and a held note, placement within a sixteenth with up to 20 ms jitter, song and SMF export without click notes, count-in 0 unchanged
- [X] T005 [US1] Register `backlog.cap_0204.ac01_record_with_count_in` in tests/pianoroll.cmake
- [X] T006 [US1] MidiRecorder in src/gui/midi_recorder.h/.cpp: setCountIn, countIn, setClickSink, start with count-in (plan, sink, origin now + length, Drop rule, status "Count-in: 1 bar"), stop during the count-in keeps nothing
- [X] T007 [US1] MainWindow in src/gui/mainwindow.cpp: Transport menu "Count-in: off / 1 bar / 2 bars" and "Count-in drums"; click sink plays the plan on the MIDI output (status when none)

## Phase 4: Polish

- [X] T008 Build `mg_core_tests` and `mg_studio_tests` (build token) and run `backlog.cap_0204.ac01`, `core.midi_record|recording`, and the studio recorder tests
- [X] T009 Re-run the targeted tests after the final `git merge main`

## Dependencies

T002, T003 → T004 → T005; T006 → T007 after T002/T003; T008, T009 last.

## Parallel example

T006 while T004 is written.

## Implementation strategy

MVP = the Qt-free plan and capture rule with the acceptance check; then the recorder and menu.
