# Tasks: MG-522 MIDI recording

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/recording-api.md, quickstart.md
**Tests**: required (test-first; red-phase log in `.autonomy/evidence/MG-522/`). All results are MOCK input; real-device recording is owner-pending.

## Phase 1: Setup

- [X] T001 Register S605 (Ableton Live 12 manual, 10.5.11 Quantizing Notes) and add MG-522 to S601 in docs/research/sources.json, docs/research/source-register.md and docs/round3/research/research-review.md; write docs/round3/research/mg-522-midi-recording.md

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write tests/core_standalone/midi_recording_check.cpp (CTest `core.midi_recording_standalone`, every preset). Cover:
  - capture, including a note held at stop and a stray note-off;
  - placement at 120 BPM and across a tempo change ("within 1 tick");
  - the quantize oracle 10/470/1000 at grid 240, which gives 0/480/960 at 100% and 5/475/980 at 50%, with the input unchanged;
  - `applyTake` refusals (`record.no_track`, `edit.locked`, `record.empty`, `record.range`), each leaving the composition unchanged;
  - locked notes and the order of existing notes stay unchanged.
- [X] T003 [P] Write tests/gui/test_midi_recording.cpp (studio, RUN_SERIAL, MOCK input through `Options::midiInputPortFactory`) covering US1-US4 and the edge cases. These include a song edited while a take is pending (Keep adds to the current song as one step; analysis C1) and attached workspace mode (one version per take, exact undo).
- [X] T004 Record the red-phase build output in .autonomy/evidence/MG-522/red-phase-build.log

## Phase 3: Foundational implementation

- [X] T005 Implement the take model in include/midigenesis/midi/recording.h and src/midi/recording.cpp: `TakeCapture`, `takeToNotes`, `quantizePreview`, and `applyTake`, which is additive and checks locks with `orch::lockViolations`.
- [X] T006 Add `MidiInputService::clockMs()` (milliseconds since the open, using the same zero as the driver timestamps) in include/midigenesis/qt/midi_devices.h and src/qt/midi_devices.cpp.

## Phase 4: User Story 1 - record into an armed track (P1)

- [X] T007 [US1] Implement `MidiRecorder` with arm, disarm, start, stop and a start-tick provider in src/gui/midi_recorder.{h,cpp}. It listens to `StudioDocument::changed` and clears the arm when the armed track is deleted (analysis U1).
- [X] T008 [US1] Wire it into MainWindow (src/gui/mainwindow.{h,cpp}):
  - the recorder;
  - "Record &arm active track" (`actionRecordArm`, checkable) and "&Record" (`actionRecord`, Ctrl+Shift+R);
  - the start tick is the transport position when the song owns the transport, otherwise 0;
  - status-bar messages.

## Phase 5: User Story 2 - review, quantize preview, keep or discard (P1)

- [X] T009 [US2] Implement `TakeReviewDialog` (`takeReviewDialog`, `takeQuantizeGrid`, `takeQuantizeStrength`, `takePreview`, `takeKeep`, `takeKeepQuantized`, `takeDiscard`) in src/gui/take_review_dialog.{h,cpp}. Stop opens it. Keep makes exactly one `StudioDocument::apply` labelled "Record notes" or "Record notes (quantized)".

## Phase 6: User Story 3 - locks (P1)

- [X] T010 [US3] Refuse to arm a locked track. If the track becomes locked after arming, refuse both start and keep. Test that the song serialization and the undo depth are unchanged after every refusal, and that locked notes stay byte-identical after a kept take (tests/gui/test_midi_recording.cpp).

## Phase 7: User Story 4 - keyboard and state (P2)

- [X] T011 [US4] Add rows for `actionRecordArm` and `actionRecord` to docs/round3/ux/keyboard.md. Add capability-map rows for the actions and the dialog controls, and regenerate the UX inventory. The review dialog must have no `namingDefects`.

## Phase 8: Polish

- [X] T012 Release build -j 16. Run the targeted ctest (midi_recording, test_midi_recording, test_midi_input, keyboard map, naming, focus, studio, ux, governance and docs). Run the core-only build and ctest. Write the logs and a README to .autonomy/evidence/MG-522/.

**Optional real validation (owner, ACTUAL)**: record from a real keyboard, keep the take, then undo. The agent does not perform or claim this.

## Dependencies

T001 and T002-T004 come first. T005 and T006 block US1. US1 blocks US2 and US3. US4 comes after US1 and US2. Polish comes last.

## MVP

US1 together with US2 (keeping a take with exact undo).

## Phase 9: Convergence

- [X] T013 Test that a take starts at the song playhead when the song owns the transport and at tick 0 otherwise, in tests/gui/test_midi_recording.cpp per Spec Assumptions (partial)
- [X] T014 Assert that a kept take is labelled "Record notes" (raw) or "Record notes (quantized)" in the history, in tests/gui/test_midi_recording.cpp per US2/AC2 (partial)
