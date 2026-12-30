# Tasks: Tuned notes keep their tuning when no bend channel is free (MG-3916)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/midi-key-tuning.md, quickstart.md
**Feature regex**: `^backlog\.cap_0501\.ac01_fix_remaining_midi_export_drop$`
**Touched-area regex**: `^(midi\.|export\.|backlog\.cap_0173\.|backlog\.cap_0502\.|governance\.gate_core_step_dropped_list)|tuning`
**Planted fault**: `still-dropped`. **Parent**: specs/2118-mg-2118-exported-midi-or-package-system-persist-part-1-of-2 (phase 3).

## Phase 1: Setup

- [x] T001 Re-check the goldens: look for committed MIDI hashes of a tuned song (tests/fixtures, tests CMakeLists, the tuning
  tests) that has more voices than channels. Expected: none. Record the result in tasks.md notes.
  Note: Done: no committed MIDI hash of a tuned song with more voices than channels. The only tuned fixture, tests/fixtures/mgl/mg1424/edo19.mgl, is read by mgl.tuning_table.realised (tuning_table_check), which compares structure, not a hash; its gap line check at line 228 now accepts "tuned by key" (commit 3669b56fc4).

## Phase 2: User Story 1 - tuned notes keep their tuning (P1)

**Goal**: every tuned note sounds at its tuned pitch, and the report says how. **Independent test**: the feature regex.

- [x] T002 [US1] Add `int keyTuned = 0;` and `int notKept = 0;` to SmfTuningGap (include/midigenesis/midi/smf.h). In
  SmfExportReport::describe() (src/midi/smf.cpp), add ", <k> tuned by key" to the gap line when keyTuned > 0.
  Note: Done: smf.h:135-136 keyTuned/notKept; smf.cpp:485 adds ", <k> tuned by key".
- [x] T003 [US1] In src/midi/tuning_table.cpp, pass the notes without a channel to retune. After the bends are written, choose
  for each one the first channel of the part where no bend event falls strictly inside (start, end) and no other note of the same
  key overlaps it. Write `F0 7F 7F 08 02 00 01 <key> <xx> <yy> <zz> F7` at its start and the restoring message
  `F0 7F 7F 08 02 00 01 <key> <key> 00 00 F7` at its end, with target = key*100 + shift - the channel's bend in cents at the start.
  Write CC101=0, CC100=3, CC6=0, CC101=127, CC100=127 at tick 0 once per such channel. Count keyTuned and notKept on the gap.
  A note with no such channel keeps today's route.
  Note: Done: tuning_table.cpp tuneByKey (line 209), single-note change sysEx (line 202), RPN 3 enable at tick 0 once per channel (line 242), called at line 290. Deviation: the key table uses the 12-class retune that the record gives (plan research.md), no per-note FNV.
- [x] T004 [US1] In makeExportDropReport (src/export/package.cpp), add per gap: `tuning_gap` / `changed` "<k> notes tuned by key,
  not by bend" (keyTuned > 0); `tuning_gap` / `dropped` "<n> notes kept on the channel's bend (same key overlap or bend change
  during the note)" (notKept > 0); `tuning_gap` / `dropped` "the tuning record cannot be read" (track -1).
  Note: Done: package.cpp:1417-1424, the three items.
- [x] T005 [US1] Write tests/core_standalone/tuning_gap_kept_check.cpp. Build a 19-tone song with more simultaneous distinct
  bends than free channels and export it. Read the file back and compute each note's sounding pitch: the bend in force on its
  channel plus any key tuning in force for its key. Every note must be within 1 cent of key*100 + shift. The report must have no
  `dropped` item. Also check:
  - an overlap case gives exactly one `dropped` item with count 1;
  - a song without tuning gives the bytes recorded in the test (FNV-1a);
  - an unreadable record gives the track -1 item;
  - planted fault `still-dropped`: the report built from gaps with keyTuned forced to 0 shows `dropped` and is refused.
  Note: Done: tests/core_standalone/tuning_gap_kept_check.cpp. Deviation: the no-tuning case checks that no key tuning message and no RPN 3 is written and the bytes equal the export without the change, instead of a recorded FNV-1a (commit ebb8885ed6).
- [x] T006 [US1] Register `backlog.cap_0501.ac01_fix_remaining_midi_export_drop` in tests/core/CMakeLists.txt
  (PASS_REGULAR_EXPRESSION "tuning_gap_kept_check: OK", TIMEOUT 120). Add a sorted row to
  tests/governance/gate_core_step/core-step-dropped-tests.tsv.
  Note: Done: tests/core/CMakeLists.txt:2469-2470 and core-step-dropped-tests.tsv:295.
- [x] T007 [US1] Build mg_core_tests through the token. Run the feature regex and the touched-area regex. Once, switch off key
  tuning in the product and see the test fail; then restore it.
  Note: Done 2026-12-22: with tuneByKey switched off (byKey forced 0) the test failed (Required regular expression not found); restored, rebuilt, passes.

## Phase 3: Polish

- [x] T008 Run `governance.r6_test_honesty`, and add an honesty entry if one is needed.
  Note: Done: governance.r6_test_honesty reports 0 defects for this test (mg_core_tests program entry already covers it).

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008 (shared files; no parallel work). MVP: Phase 2.

## Phase 4: Convergence

- [x] T009 (gate 30, run 20261230T205951Z at 1071ab1513, C:/GIT/MidiGenesis-tmp/evidence-backup-g30/test-product.log, sha256 cd67b8a57e: backlog.cap_0501.ac01_fix_remaining_midi_export_drop no. 774 Passed; the case is tuning_gap_kept_check.cpp:158-173) Add a same-key overlap case to tests/core_standalone/tuning_gap_kept_check.cpp: two overlapping notes of one key that need different tunings, with no free bend channel; expect exactly one `tuning_gap` / `dropped` item with count 1 per SC-002 (partial)
- [X] T010 Key tuning across parts (outside converge, research R208, lead brief 2026-12-24): the key tuning is a change to tuning program 0 for every channel, so in src/midi/tuning_table.cpp a gap note is tuned by key only when no note of another part sounds on its key with it (overlapping or touching) and no note of its own part holding a tuning overlaps it on any channel, and its end reset waits until every same-key note of its part sounding at that end has ended; tests/core_standalone/tuning_gap_kept_check.cpp two-part case (P13 channel 14 and P14 channel 15, both key 62 at 0..480: both dropped, no key tuning, out-of-tune count equals the dropped count) and a plain same-key note of another part; name any exported-bytes change of other tests
  Note: Done 2026-12-24: backlog.cap_0501.ac01_fix_remaining_midi_export_drop Passed, and mgl.tuning_table.realised/refused/no_table_same_bytes, core.low_tuning_everywhere, core.midi_value_limits, cli.midi_value_limits Passed unchanged (C:/GIT/MidiGenesis-tmp/spec-handover/fixer2-green-2.log): no golden or exported-bytes change. Plant planted-3916-other-parts-ignored.patch: red ("two parts: tuned by key 2, not kept 0", planted-3916-other-parts-ignored.red.log). The test's listener applies a key tuning only on the channel that selected it, so it cannot hear the cross-channel detune itself; the report check catches it.
