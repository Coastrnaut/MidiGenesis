# Tasks: MG-523 External MIDI output

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/midi-output-api.md, quickstart.md
**Tests**: required and written first. The red-phase log goes in `.autonomy/evidence/MG-523/`. Every timing result comes from the MOCK port and MOCK clock. ACTUAL device validation is owner-pending.

## Phase 1: Setup

- [X] T001 Register S603 (midiOutShortMsg) and S604 (midiOutReset), and add MG-523 to S602 and S151, in docs/research/sources.json, docs/research/source-register.md and docs/round3/research/research-review.md. Write docs/round3/research/mg-523-external-midi-output.md.

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write tests/core_standalone/midi_output_check.cpp (`core.midi_output_standalone`, every preset). It covers:
  - schedule order and times;
  - program change first;
  - mute and solo;
  - "at equal times: program, controls, note-offs, note-ons";
  - playback from an offset;
  - the safe reset: N note-offs, then 64 controller messages, with a `static_assert(kResetControllersPerChannel == 4)`.
- [X] T003 [P] Write tests/gui/test_midi_output.cpp (studio, RUN_SERIAL, MOCK port injected through `Options::midiOutputPortFactory`, MOCK clock). It covers US1–US4, the edge cases (including song edits during playback, analysis C1), and an API-ENUMERATION smoke test of the WinMM output list.
- [X] T004 Record the red-phase build output in .autonomy/evidence/MG-523/red-phase-build.log.

## Phase 3: Foundational implementation

- [X] T005 Implement `scheduleComposition` and `safeResetMessages` in include/midigenesis/midi/output_schedule.h and src/midi/output_schedule.cpp.
- [X] T006 Implement `MidiOutputPort`, the WinMM output port, `MockMidiOutputPort` and `MidiOutputService` in include/midigenesis/qt/midi_devices.h and src/qt/midi_devices.cpp. The service sends with a 2 ms precise timer, uses a replaceable clock and `pump()`, tracks sounding notes, sends the safe reset in `stop()`, and handles loss.

## Phase 4: User Story 1 - choose an output (P1)

- [X] T007 [US1] Add the output combo (`midiOutputDevice`) and status (`midiOutputStatus`) to src/gui/midi_devices_dialog.{h,cpp}. The remembered `midi/outputDevice` is only preselected. Add `Options::midiOutputPortFactory` and `midiOutput()` in src/gui/mainwindow.{h,cpp}. Nothing is opened at startup.

## Phase 5: User Story 2 - play externally (P1)

- [X] T008 [US2] Add Transport > "Play on e&xternal MIDI device" (`actionPlayExternal`). It stops the in-app transport, then plays the current song. In-app Play stops external playback (FR-007). Code goes in src/gui/mainwindow.cpp.

## Phase 6: User Story 3 - safe reset (P1)

- [X] T009 [US3] Add Transport > "MIDI &panic (all notes off)" (`actionMidiPanic`). Stop also stops external playback with the safe reset. The studio sends the reset on close, and on a device change, at the end of the song, and on restart (through the service). Code goes in src/gui/mainwindow.cpp.

## Phase 7: User Story 4 - loss (P2)

- [X] T010 [US4] A lost device stops playback and makes no further send attempts; no reset is attempted on a device that is gone (analysis U1). Test in tests/gui/test_midi_output.cpp.

## Phase 8: Polish

- [X] T011 Add keyboard.md rows for `actionPlayExternal` and `actionMidiPanic` and capability-map rows for the actions and dialog controls, then regenerate the UX inventory.
- [X] T012 Run the Release build (-j 16), the targeted ctest, and the core-only build and ctest. Put the logs and a README in .autonomy/evidence/MG-523/ with MOCK, API-ENUMERATION and ACTUAL sections.

**Optional real validation (owner, ACTUAL)**: play to a hardware synthesizer or a loopback port, stop in the middle of a note, unplug during playback, and listen for stuck notes. The agent does not perform this step or claim its result.

## Dependencies

T001 → T002–T004 → T005 and T006 → US1 → US2 → US3 → US4 → Polish.

## Phase 9: Convergence

- [X] T013 Test that choosing a missing MIDI output is refused with midi.device_missing, shows the reason and opens nothing, in tests/gui/test_midi_output.cpp per Spec Edge Cases (partial)
