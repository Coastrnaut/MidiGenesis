# Tasks: An armed track finds its MIDI input again after a replug (MG-1434)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/midi-input-reconnect.md](contracts/midi-input-reconnect.md)

**Tests**: requested by the ledger acceptance (`gui.midi_input.reconnect_same_name`).

## Phase 1: Setup

- [X] T001 Confirm the existing MG-521/MG-522 tests (tests/gui/test_midi_input.cpp, tests/gui/test_midi_recording.cpp) as the unchanged baseline (no edit)

## Phase 2: Foundational (input service)

- [X] T002 Add `setReconnectSameName`, `reconnectSameName`, `reconnects`, `inputLatencyMs`, `latencySamples`, `latencyText`, `setClock` to include/midigenesis/qt/midi_devices.h per the contract
- [X] T003 In src/qt/midi_devices.cpp keep the presence timer running while Lost when the mode is on; `checkPresence` reopens only when `devices()` contains exactly `chosen_` ("Keys A (2)" never matches "Keys A"); reason "reconnected"; a failed reopen stays Lost and retries next check; `choose(other)`, `choose("")`/turnOff clear the name and cancel (FR-001, FR-002, FR-007)
- [X] T004 In src/qt/midi_devices.cpp record per handled message `max(0, clock() - timeMs)` in a ring of at most 32 values; median in whole ms (lower median for even counts); kept across reconnects of the same name, cleared on another choice (FR-004)

## Phase 3: User Story 1 - reconnect while armed (P1)

**Independent test**: `gui.midi_input.reconnect_same_name`.

- [X] T005 [US1] In src/gui/midi_recorder.cpp/.h turn the reconnect mode on at `arm`, off at `disarm`; on Lost → Connected with reason "reconnected" while armed set status "MIDI input <name> is back: <track> is armed on it again (<latencyText>)" (FR-003, FR-005)
- [X] T006 [US1] Write tests/gui/test_midi_input_reconnect.cpp: armed replug of "Keys A" reopens it once with no other open; "Keys B"/"Keys A (2)" only → stays Lost; next take records into the armed track; latency shown equals the median of injected delays; "not measured yet" without messages; a reconnect never starts a take (spec Edge Cases)
- [X] T007 [US1] Register CTest alias `gui.midi_input.reconnect_same_name` in tests/qt/CMakeLists.txt (offscreen, timeout)

## Phase 4: User Story 2 - nothing reopens when unarmed (P1)

- [X] T008 [US2] In tests/gui/test_midi_input_reconnect.cpp cover disarm-then-return (no reopen) and rely on the unchanged MG-521 test for never-armed (FR-006)

## Phase 5: Polish

- [X] T009 Build mg_studio_tests through the token and run the alias plus test_midi_input and test_midi_recording; record results in quickstart.md

## Dependencies

T002 → T003, T004 → T005 → T006/T008 → T007 → T009. T006 and T008 share a file (sequential).

## Implementation Strategy

MVP is US1 (T002-T007); US2 is a guard on the same change.

## Phase 6: Convergence

- [X] T010 Cover the busy-on-return edge case in tests/gui/test_midi_input_reconnect.cpp: the returning "Keys A" is busy, the input stays Lost with reason `midi.device_busy` and the next check after it frees reconnects, per spec Edge Cases (partial)
