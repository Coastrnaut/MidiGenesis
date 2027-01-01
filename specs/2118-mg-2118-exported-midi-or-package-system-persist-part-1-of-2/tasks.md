# Tasks: Exports keep what they drop today, part 1 of 2 (MG-2118)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/export-items.md, quickstart.md

**Feature regex**: `^backlog\.cap_0501\.ac0[1-5]_`.
**Touched-area regexes**:
- `^(core\.|backlog\.cap_0211\.|cli\.r6_export_report)`;
- plus `ctest --preset agent-ninja-product`, because tests/ and CMake files change.

**Planted faults**: still-dropped, marks-missing, resampled-curve, order-swapped, absolute-bar.

**Parts**: one phase per proposed id (MG-2118a..d, allocated by the lead). Parts a and b share src/export/package.cpp, in different
functions; run them in one slot or in sequence.

## Phase 1: Setup

- [x] T001 Re-check the goldens before any change, and record the result in the part's commit message: grep tests/fixtures and the
  tests/ CMakeLists for committed MusicXML or MIDI hashes of songs with controllers, sustain, tempo runs or tuning gaps. The expected
  result is none (tests/fixtures/r6_export/planted.export_report.json has no `controllers` item). Name any golden found in the commit
  and in this folder's notes.
  Note 2026-12-31, looked up again: two goldens found. tests/fixtures/mgl/compile/reference.mgl has a sustain controller (CC 64);
  its MIDI hash stands in compile/oracle.json and as mgl.reference_compile in tests/fixtures/regression/library_v1.txt to v7.
  tests/fixtures/factory_places/warnings-reply.txt has a pitch bend; its MIDI hash stands in warnings-post-before.json. Both are
  unchanged. No MusicXML hash.

## Phase 2: User Story 3 - controller round trip (MG-2118c, P1)

**Goal**: controller curves, sustain and note order survive the file.
**Independent test**: AC-3 and AC-4.

- [x] T002 [US3] Write tests/core_standalone/controller_roundtrip_check.cpp with two modes.
  - Mode `swell`: build a track with an MG-2171 expression swell, sustain pedal and notes that start together. Run
    compositionToSmf -> writeSmf -> readSmf -> smfToComposition. The controls (tick, type, a, b, order at a tick) and the note order
    (start, pitch) must be equal.
  - Mode `imported`: write an SMF with a dense CC 1 curve (one point every 10 ticks, two at one tick). Import it, export it, and the
    CC events must be equal. Then apply roll::applyExpressionEdit on one span and export: every point outside the span must be equal.
  - Planted faults: `resampled-curve` (thin the exported curve to every other point; must fail) and `order-swapped`.
- [x] T003 [US3] Register both modes in tests/core/CMakeLists.txt:
  - `backlog.cap_0501.ac03_keep_editable_swell_breakpoint_throu`
  - `backlog.cap_0501.ac04_keep_imported_cc_curve_export`

  Both use PASS_REGULAR_EXPRESSION "controller_roundtrip_check: OK" and TIMEOUT 120.
- [x] T004 [US3] Only where T002 fails, fix src/midi/smf.cpp: the writer (~614-626; it already writes controllers before note-ons
  at equal ticks) or the reader (~930). Keep the V1/V2/V3 version behaviour for other inputs, and say in the commit which case
  failed. When nothing fails, record "no code change needed".

## Phase 3: User Story 1 - tuning gaps (MG-2118a, P2)

**Goal**: tuned notes keep their tuning.
**Independent test**: AC-1.

- [x] T005 [US1] Add `bool keyTuned = false;` and `int sameKeyOverlaps = 0;` to SmfTuningGap in include/midigenesis/midi/smf.h. In describe(), say "tuned by key"
  when keyTuned is set.
- [x] T006 [US1] In applyTuning (src/midi/tuning_table.cpp:294), handle each note with channel < 0:
  - before its note-on, insert an MTS real-time single-note tuning change `F0 7F 7F 08 02 00 01 <key> <xx> <yy> <zz> F7` on its part
    track;
  - after its note-off, insert the restoring message;
  - once per track, insert RPN 0x0003 = 0;
  - set keyTuned on the gap;
  - a note overlapping a same-key note on that channel that needs another tuning keeps today's route and counts in sameKeyOverlaps.

  Songs without a tuning record stay untouched.
- [x] T007 [US1] In makeExportDropReport (src/export/package.cpp:1225), add one item per tuning gap: kind `tuning_gap`, disposition
  `changed` when keyTuned, or `dropped` when the tuning record cannot be read (track -1) or sameKeyOverlaps > 0 (a second item). Use the detail texts of
  data-model.md. dropAudibility(`tuning_gap`) stays `audible` (the default branch, src/export/package.cpp:1145); no change.
- [x] T008 [US1] Write tests/core_standalone/tuning_gap_kept_check.cpp.
  - Build a 19-tone song with more simultaneous distinct bends than there are free channels.
  - Read the file back: every note is within 1 cent of its tuned pitch, from either a bend or a key tuning message.
  - The report has no `dropped` MIDI item.
  - A song without tuning gives the same bytes as before the change (FNV hash recorded in the test).
  - A same-key overlap case gives one `dropped` item with count 1.
  - Planted fault: `still-dropped`.
- [x] T009 [US1] Register `backlog.cap_0501.ac01_fix_remaining_midi_export_drop` in tests/core/CMakeLists.txt.

## Phase 4: User Story 2 - score dynamics (MG-2118b, P2)

**Goal**: the score shows the dynamics.
**Independent test**: AC-2.

- [x] T010 [US2] In toMusicXml (src/export/package.cpp ~479), derive and write the following from the part's controls, placed by
  measure and offset like the dynamics marks (~587):
  - wedges from CC 11 / CC 7 runs: one direction, change >= 16, length >= one beat;
  - pedal marks from CC 64: >= 64 is down; not on the drum part;
  - "rit." or "accel." words for two or more successive falling or rising tempo points, on part 1 only.
- [x] T011 [US2] Change the `controllers` drop item to "<n> of <m> controller events not written", and leave it out when n = 0, in
  src/export/package.cpp.
- [x] T012 [US2] Write tests/core_standalone/musicxml_expression_marks_check.cpp.
  - Expect 1 crescendo, pedal start/stop pairs at the bar starts and 1 "rit.".
  - readMusicXml and checkMusicXmlStructure both pass.
  - A song without controllers gives its pre-change bytes (hash in the test).
  - Planted fault: `marks-missing`.
- [x] T013 [US2] Register `backlog.cap_0501.ac02_keep_dynamics_musicxml_export` in tests/core/CMakeLists.txt.

## Phase 5: User Story 4 - bridge tempo (MG-2118d, P3)

**Goal**: the bridge keeps its tempo change.
**Independent test**: AC-5.

- [x] T014 [US4] Add a `bridge` case to tests/core_standalone/template_tempo_check.cpp, selected by argument: a bridge whose tempo
  changes two bars after its start, adapted by a template that moves the bridge. Planted fault: `absolute-bar`.
- [x] T015 [US4] Register the same program with the argument as `backlog.cap_0501.ac05_keep_relative_tempo_change_when_appl` in
  tests/core/CMakeLists.txt. Leave `backlog.cap_0211.ac02_template_keeps_tempo_ramp` unchanged.

## Phase 6: Polish

- [x] T016 Run the feature regex, the touched-area regexes and agent-ninja-product through the test pool. Report per part. No
  provider calls and no metric rows.

## Dependencies

- T001 comes first.
- Phases 2, 3 and 5 are independent of each other. Phase 4 follows Phase 3 in the same slot, because both change package.cpp.
- T016 comes last.

## Parallel example

T002 and T008 are in different files and can be written in parallel. T014 can run beside either.

## Implementation strategy

MVP: MG-2118c (the P1 round trip). Then a, b and d.
