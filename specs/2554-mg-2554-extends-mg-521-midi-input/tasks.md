# Tasks: Check MIDI loopback (MG-2554)

**Input**: design documents in `specs/2554-mg-2554-extends-mg-521-midi-input/`
**Tests**: requested (AC #1-#3, `backlog.r8_281.ac01..ac03`).

## Phase 1: Foundational (Qt-free core)

- [X] T001 Probe identity, `Probe`/`Arrival`/`Report`/`Verdict`, constants (64 default, 1..256, 10 ms, 500 ms, 20 ms, channel index 15), `makeProbes`, `matchLoopback` (received + lost == sent, late <= received, reordered, duplicates, other, p95 nearest rank whole ms) and `reportText` per contracts/midi-check-report.md in include/midigenesis/midi/loopback_check.h and src/midi/loopback_check.cpp
- [X] T002 [P] Core tests as slot `reportCore` in tests/gui/test_midi_loopback_check.cpp (none back, drops, reorder, late, duplicates, foreign messages, p95, report text) (moved: the MIDI tests live in mg_studio_tests)

## Phase 2: User Story 1 - A working loopback reports every note back (P1)

- [X] T003 [US1] `MidiOutputService::sendNow(packed)` (connected and not playing; a failed send is a loss) and a send observer on `MockMidiOutputPort` in include/midigenesis/qt/midi_devices.h and src/qt/midi_devices.cpp
- [X] T004 [US1] `qt::MidiLoopbackCheck` (start(count) with refusals midi.no_output, midi.no_input, midi.output_busy, midi.recording, midi.check_running, midi.bad_count; timer sends; collects input messages; settle; safe reset via stop(); loss stops it; `finished(Report)`) in include/midigenesis/qt/midi_loopback_check.h and src/qt/midi_loopback_check.cpp
- [X] T005 [US1] Test slot `loopbackAllReceived` in tests/gui/test_midi_loopback_check.cpp; alias backlog.r8_281.ac01 in tests/qt/CMakeLists.txt

## Phase 3: User Story 2 - A broken loopback is not reported as working (P1)

- [X] T006 [US2] Test slots `unwiredInputAllLost` (alias backlog.r8_281.ac02) and `partialLoopbackCounts` in tests/gui/test_midi_loopback_check.cpp

## Phase 4: User Story 3 - The check is safe (P1)

- [X] T007 [US3] Test slot `refusesUnsafeStarts` (no output, no input, playing, recording, running, bad count; nothing sent; song unchanged; safe reset after a check) with alias backlog.r8_281.ac03 in tests/gui/test_midi_loopback_check.cpp
- [X] T008 [US3] "Check loopback" button (enabled only with both devices connected), report label and `setRecordingActive` predicate in src/gui/midi_devices_dialog.h and src/gui/midi_devices_dialog.cpp; one additive line in `MainWindow::midiDevicesDialog()` in src/gui/mainwindow.cpp

## Phase 5: Polish

- [X] T009 One paragraph on Transport > MIDI devices and Check loopback in docs/guides/professional.md
- [X] T010 Run `^governance\.(interface_index|r6_test_honesty)$`; regenerate the interface index if the new dialog control is indexed

## Dependencies

T001 -> T002; T001 + T003 -> T004 -> T005..T007 -> T008 -> T009, T010.
