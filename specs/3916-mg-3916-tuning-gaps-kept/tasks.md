# Tasks: Tuned notes keep their tuning when no bend channel is free (MG-3916)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/midi-key-tuning.md, quickstart.md
**Feature regex**: `^backlog\.cap_0501\.ac01_fix_remaining_midi_export_drop$`
**Touched-area regex**: `^(midi\.|export\.|backlog\.cap_0173\.|backlog\.cap_0502\.|governance\.gate_core_step_dropped_list)|tuning`
**Planted fault**: `still-dropped`. **Parent**: specs/2118-mg-2118-exported-midi-or-package-system-persist-part-1-of-2 (phase 3).

## Phase 1: Setup

- [ ] T001 Re-check the goldens: look for committed MIDI hashes of a tuned song (tests/fixtures, tests CMakeLists, the tuning
  tests) that has more voices than channels. Expected: none. Record the result in tasks.md notes.

## Phase 2: User Story 1 - tuned notes keep their tuning (P1)

**Goal**: every tuned note sounds at its tuned pitch, and the report says how. **Independent test**: the feature regex.

- [ ] T002 [US1] Add `int keyTuned = 0;` and `int notKept = 0;` to SmfTuningGap (include/midigenesis/midi/smf.h). In
  SmfExportReport::describe() (src/midi/smf.cpp), add ", <k> tuned by key" to the gap line when keyTuned > 0.
- [ ] T003 [US1] In src/midi/tuning_table.cpp, pass the notes without a channel to retune. After the bends are written, choose
  for each one the first channel of the part where no bend event falls strictly inside (start, end) and no other note of the same
  key overlaps it. Write `F0 7F 7F 08 02 00 01 <key> <xx> <yy> <zz> F7` at its start and the restoring message
  `F0 7F 7F 08 02 00 01 <key> <key> 00 00 F7` at its end, with target = key*100 + shift - the channel's bend in cents at the start.
  Write CC101=0, CC100=3, CC6=0, CC101=127, CC100=127 at tick 0 once per such channel. Count keyTuned and notKept on the gap.
  A note with no such channel keeps today's route.
- [ ] T004 [US1] In makeExportDropReport (src/export/package.cpp), add per gap: `tuning_gap` / `changed` "<k> notes tuned by key,
  not by bend" (keyTuned > 0); `tuning_gap` / `dropped` "<n> notes kept on the channel's bend (same key overlap or bend change
  during the note)" (notKept > 0); `tuning_gap` / `dropped` "the tuning record cannot be read" (track -1).
- [ ] T005 [US1] Write tests/core_standalone/tuning_gap_kept_check.cpp. Build a 19-tone song with more simultaneous distinct
  bends than free channels and export it. Read the file back and compute each note's sounding pitch: the bend in force on its
  channel plus any key tuning in force for its key. Every note must be within 1 cent of key*100 + shift. The report must have no
  `dropped` item. Also check:
  - an overlap case gives exactly one `dropped` item with count 1;
  - a song without tuning gives the bytes recorded in the test (FNV-1a);
  - an unreadable record gives the track -1 item;
  - planted fault `still-dropped`: the report built from gaps with keyTuned forced to 0 shows `dropped` and is refused.
- [ ] T006 [US1] Register `backlog.cap_0501.ac01_fix_remaining_midi_export_drop` in tests/core/CMakeLists.txt
  (PASS_REGULAR_EXPRESSION "tuning_gap_kept_check: OK", TIMEOUT 120). Add a sorted row to
  tests/governance/gate_core_step/core-step-dropped-tests.tsv.
- [ ] T007 [US1] Build mg_core_tests through the token. Run the feature regex and the touched-area regex. Once, switch off key
  tuning in the product and see the test fail; then restore it.

## Phase 3: Polish

- [ ] T008 Run `governance.r6_test_honesty`, and add an honesty entry if one is needed.

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008 (shared files; no parallel work). MVP: Phase 2.
