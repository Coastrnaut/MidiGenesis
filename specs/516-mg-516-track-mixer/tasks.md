# Tasks: MG-516 Track mixer

**Input**: spec.md, plan.md, data-model.md, contracts/mixer.md, research.md
**Tests**: Required (test-first). The red-phase log goes to `.autonomy/evidence/MG-516/red-phase-build.log`.

## Phase 1: Setup

- [X] T001 Register S485 (Ableton Live 12 manual ch. 18 Mixing) and S150 (now also informing MG-516) in `docs/research/sources.json` and `source-register.md`; write `docs/round3/research/mg-516-track-mixer.md`

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write `tests/unit/test_mixer.cpp`:
  - the 64-combination mute/solo truth table for 3 tracks ("not muted and (no solo or soloed)")
  - a solo render sample-identical to the mute render
  - preview mute
  - `setMidiVolume` and `setMidiPan` upsert/remove at tick 0, with refusals `mixer.locked`, `mixer.bad_value` and `mixer.no_track`
  - `compositionToSmf` → `smfToComposition` round trip carrying CC7/CC10 with muted tracks kept
  - `applyPreviewMix` leaves the input unchanged, scales velocity within 1..127, and its values never appear in `toJson`
  - `PreviewMix::key` is stable, with "" when neutral
- [X] T003 [P] Write `tests/core_standalone/mixer_check.cpp` and register `core.mixer_standalone`
- [X] T004 [P] Write `tests/gui/test_track_mixer.cpp` (RUN_SERIAL):
  - dock, action and accessible names; the legend mentions export
  - state texts for solo, mute and preview mute
  - one undo step per song edit, and zero undo steps and an unchanged document per preview edit
  - a locked track's MIDI volume is refused
  - Play renders the preview mix (key changes, re-render), and a preview change invalidates the song
  - an all-preview-muted Play reports nothing to preview
- [X] T005 Build, and record the red phase

## Phase 3: User Story 1 - Solo and mute (P1)

- [X] T006 [US1] Implement `include/midigenesis/export/mixer.h` and `src/export/mixer.cpp` (audibility rule, mute/solo setters)

## Phase 4: User Story 2 - Export meaning (P1)

- [X] T007 [US2] Implement the CC7/CC10 tick-0 edits ("-1 = none, 0..127") and `PreviewMix`/`applyPreviewMix` ("trim -24..+12 dB", velocity "clamped 1..127")
- [X] T008 [US2] Implement `src/gui/track_mixer.{h,cpp}` (legend, table, state text, reset, queued refresh) and wire the dock `trackMixerDock`, the action `actionTrackMixer` and `trackMixer()` in `src/gui/mainwindow.{h,cpp}`

## Phase 5: User Story 3 - Hear the mix (P2)

- [X] T009 [US3] Make MainWindow `togglePlayback` render `applyPreviewMix` with the content key `song|<mix key>`, and have `previewMixChanged` invalidate the song in the transport

## Phase 6: Polish

- [X] T010 Update `scripts/ux_gui_inventory.py` if needed, regenerate the UX inventory, add capability-map rows, and run `ux.*`
- [X] T011 Light checks (Release, targeted ctest incl. `regression.*`, `test_export`; core preset), arch/research checks, and evidence README in `.autonomy/evidence/MG-516/`; commit

## Dependencies

T001 → T002..T004 [P] → T005 → T006 → T007 → T008 → T009 → T010 → T011.

## Implementation strategy

MVP = US1 and US2 (correct solo, distinct export meaning). US3 connects the mix to playback. Real speaker listening is owner-pending.
