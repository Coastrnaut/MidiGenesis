# Tasks: Loop playback that takes changes at the next pass (MG-1425)

**Input**: `specs/1425-mg-1425-audio-render-and-preview-musician-create-part-2/` (plan, research, data-model, contracts/loop-transport.md)
**Tests**: requested by the acceptance (`gui.transport.swap_at_next_loop_start`, `gui.transport.external_midi_loop`).

## Phase 1: Setup

- [X] T001 Create tests/qt/test_loop_transport.cpp (QtTest skeleton, guiless main, offscreen) with a small fixture composition (120 bpm, 4/4, two tracks, notes that cross a bar-2 loop end and a note starting before the loop)

## Phase 2: Foundational

- [X] T002 Declare and implement `scheduleLoopPass(const Composition&, double loopStart, double loopEnd)` in include/midigenesis/midi/output_schedule.h and src/midi/output_schedule.cpp: empty when `loopEnd - loopStart < 0.001`; program change of every audible track at 0; controls and note-ons with `start <= t < end` at `t - start`; note-offs at `min(noteEnd, end) - start` only for notes struck in the pass; note-offs before note-ons at equal times; ends with no note sounding

## Phase 3: User Story 1 - Hear a change on the next pass (P1)

**Goal**: queued preview audio starts exactly at the next loop start without stopping. **Independent test**: read PCM through the loop wrap and compare with the old and new renders.

- [X] T003 [US1] Add `queuePcmAtLoopStart(QByteArray)`, `hasQueuedPcm()`, `swapsApplied()` to `PcmSource` in include/midigenesis/qt/playback.h and src/qt/playback.cpp: refuse when not looping, streaming, empty or a different frame count per byte layout; at the wrap in `readData` swap `pcm_`, clamp loop bounds to the new length, count the swap; `setPcm` drops a queued block
- [X] T004 [US1] Add `TransportService::queueAtNextLoopStart(owner, contentKey, c, opt, backend)` in include/midigenesis/qt/transport.h and src/qt/transport.cpp: `transport.not_owner` unless owner holds the transport; `transport.no_loop` without a loop; `transport.swap_unsupported` when streaming; `transport.empty` without audible notes; render through the render cache like `claimAndLoad`; queue the PCM; remember the key so a later `claimAndLoad(owner, ..., key, ...)` after the swap is a no-op
- [X] T005 [US1] Slot `swapAtNextLoopStart` in tests/qt/test_loop_transport.cpp: claim + loop + play (logical), read half a pass, queue a changed version, read across the wrap; bytes before the wrap equal the old render's loop region, bytes after equal the new render's loop start; still playing; `swapsApplied()==1`; `claimAndLoad` with the queued key afterwards leaves `renderCount()` and the position unchanged (FR-002); a second queue before the wrap replaces the first (latest wins); refusals for no loop and non-owner; stop then play restarts at the loop with nothing from before (frame reset, queued block cleared)

## Phase 4: User Story 2 - Loop selected bars on an external MIDI instrument (P1)

**Goal**: looped external playback with clipped passes, released notes at each wrap, queued change at next pass. **Independent test**: mock port + test clock over three passes.

- [X] T006 [US2] Add `playLoop(c, start, end)`, `queueLoopChange(c)`, `looping()`, `loopPasses()` to `MidiOutputService` in include/midigenesis/qt/midi_devices.h and src/qt/midi_devices.cpp: errors `midi.no_output`, `midi.bad_loop`, `midi.empty`, `midi.not_looping`; pass k starts at `start0 + k * lengthMs`; at the wrap send note-offs for anything still sounding, apply a queued composition, restart the pass; `stop()` keeps the safe reset and clears loop state; loss stops as today
- [X] T007 [US2] Slot `externalMidiLoop` in tests/qt/test_loop_transport.cpp: three passes on the mock clock; each pass begins with program changes and the region's first note-on at its exact start; no note-on of a note at or after the loop end; the crossing note's note-off at the loop end; `soundingNotes()==0` at each wrap and after stop (safe reset sent); queued change heard from the next pass; refusals `midi.bad_loop`, `midi.empty`, `midi.not_looping`; pure `scheduleLoopPass` balance check
- [X] T008 [US2] Register CTest aliases `gui.transport.swap_at_next_loop_start` and `gui.transport.external_midi_loop` (`mg_qt_tests test_loop_transport <slot>`, offscreen env, TIMEOUT 300) in tests/qt/CMakeLists.txt

## Phase 5: Polish

- [X] T009 Reconfigure, build `mg_qt_tests`, run `gui\.transport\.|test_loop_transport|test_midi_output|test_loop_region_audition|test_transport|test_playback` and fix failures

## Dependencies

T001 → T005, T007; T002 → T006; T003 → T004 → T005; T006 → T007; T008 after T005/T007; T009 last. US1 and US2 are independent.

## Strategy

MVP: US1 and US2 together (both P1 acceptance criteria). Implement core first, then services, then tests.

## Phase 6: Convergence

- [X] T010 Cover mute in the loop pass: a muted track in the `scheduleLoopPass` check of tests/qt/test_loop_transport.cpp sends no program change and no note per FR-009 (partial)
