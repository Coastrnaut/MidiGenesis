# Tasks: MG-521 MIDI input

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/midi-input-api.md, quickstart.md
**Tests**: required (test-first; red-phase log in `.autonomy/evidence/MG-521/`). Every test result is labelled MOCK or API-ENUMERATION; ACTUAL device checks are owner-pending.

## Phase 1: Setup

- [X] T001 Register S600 (midiInOpen), S601 (MIM_DATA) and S602 (Windows MIDI Services overview) and reuse S151 in docs/research/sources.json, docs/research/source-register.md and docs/round3/research/research-review.md; write docs/round3/research/mg-521-midi-input.md, recording that the WinMM API was chosen

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write tests/core_standalone/midi_live_check.cpp. Data-model rules to cover:
  - "status 0x9n with data2 = 0 decodes as NoteOff with velocity 0";
  - "0xF0..0xFF yield no message";
  - "a data byte with the high bit set is invalid";
  - pack/decode round trip for all seven kinds;
  - `noteName(60) == "C4 (60)"`.

  Register `core.midi_live_standalone` in tests/CMakeLists.txt.
- [X] T003 [P] Write tests/gui/test_midi_input.cpp (MOCK port; studio test, RUN_SERIAL in tests/CMakeLists.txt) covering US1-US4 and the API-ENUMERATION smoke test `winmmEnumerationSmoke`.
- [X] T004 Record the red-phase build output (missing headers) in .autonomy/evidence/MG-521/red-phase-build.log.

## Phase 3: Foundational implementation

- [X] T005 Implement the core codec in include/midigenesis/midi/live.h and src/midi/live.cpp: `decodeShort`, `packShort`, `pack`, `noteName`, `describe`. No Qt and no `windows.h`.
- [X] T006 Implement `MidiInputPort`, `MockMidiInputPort`, `disambiguateDeviceNames` and the WinMM port in include/midigenesis/qt/midi_devices.h and src/qt/midi_devices.cpp, and link Winmm in src/qt/CMakeLists.txt. The callback only posts; it never calls `midiIn*` from inside the callback.

## Phase 4: User Story 1 - choose a device (P1)

- [X] T007 [US1] Implement `MidiInputService` with `choose`, `turnOff` and `devices`. States: "Off, Connected, Lost or Failed". Codes: `midi.device_missing`, `midi.device_busy`, `midi.open_failed`, `midi.no_port`. Put it in include/midigenesis/qt/midi_devices.h and src/qt/midi_devices.cpp.
- [X] T008 [US1] Add `MidiDevicesDialog` (`midiDevicesDialog`, `midiInputDevice`, `midiRefresh`, `midiInputStatus`, `midiInputActivity`) in src/gui/midi_devices_dialog.{h,cpp}. It shows the remembered name from settings key `midi/inputDevice` (a missing one as "Name (not connected)", disabled; analysis I1) but never opens it at startup.
- [X] T009 [US1] Wire it into MainWindow in src/gui/mainwindow.{h,cpp}: the service is built from `Options::midiInputPortFactory` (WinMM port by default; tests inject the mock before construction so they can assert 0 enumerations and 0 opens at startup, analysis U1), Transport > MIDI devices... (`actionMidiDevices`, access key D), the `midiInput()` and `midiDevicesDialog()` accessors, and a status-bar message when the state changes.

## Phase 5: User Story 2 - activity without recording (P1)

- [X] T010 [US2] Deliver messages through a queued post with a generation check, and drop stale posts. Keep the count and the last message in memory only. The dialog's activity label shows `describe()`. Test: after 1,000 messages the song, undo depth and revision token are unchanged (tests/gui/test_midi_input.cpp).

## Phase 6: User Story 3 - unplug and errors (P1)

- [X] T011 [US3] Handle a close the service did not request, and run `checkPresence()` from a 2 s timer while connected. On loss, set the state to Lost and close the port; nothing else is opened. Tests in tests/gui/test_midi_input.cpp cover unplug, a name missing from the poll, a busy device, a missing device, and no delivery after loss.

## Phase 7: User Story 4 - keyboard and accessibility (P2)

- [X] T012 [US4] Give every dialog control an accessible name. The status and activity labels must not take focus. Add `actionMidiDevices` to docs/round3/ux/keyboard.md, add capability-map rows and regenerate the UX inventory (docs/round3/ux/inventory.{json,md}).

## Phase 8: Polish

- [X] T013 Release build with -j 16. Run the targeted ctest (midi_live, test_midi_input, keyboard_action_map, accessible_naming, focus_traversal, ux and governance/docs). Build the core-only configuration and run its ctest; this is the FR-010 proof that the core does not use the platform MIDI API (analysis C1). Write the logs and README to .autonomy/evidence/MG-521/, with sections for MOCK, API-ENUMERATION and ACTUAL (not performed).

**Optional real validation (owner, ACTUAL)**: connect a real MIDI keyboard, choose it, play, unplug, and record what is observed. The agent does not perform this step and does not claim its result.

## Dependencies

T001 and T002–T004 come first. T005 and T006 block US1–US3. US1 blocks US2 and US3. US4 comes after US1. Polish comes last.

## Parallel opportunities

T002 and T003 can be written in parallel. T005 (core) and T006 (service layer) touch disjoint files.

## MVP

US1 together with US2.

## Phase 9: Convergence

- [X] T014 Add a MOCK test that a repeated close and turn-off are harmless and leave the state Off in tests/gui/test_midi_input.cpp per Spec Edge Cases (partial)
