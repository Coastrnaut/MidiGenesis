# Tasks: Overdub latency offset and one-step overdub/replace keep (MG-1636)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/take-mode.md
**Feature test regex**: `^backlog\.cap_0229\.ac01_` (test `backlog.cap_0229.ac01_overdub_latency_compensated`, pass text
`overdub_latency_check: OK`). Reruns (unchanged areas): `^core\.midi_recording_standalone$|^backlog\.cap_0204\.ac01_`.
**Planted faults** (each must make the check fail): (a) `compensate` returns the take unchanged → notes late by 40 ms;
(b) replace removes notes outside the span → an outside note differs; (c) replace written as two commits (remove, then
add) → undo depth rises by 2; (d) region-lock check skipped → a classic-song keep over a region lock is accepted.
**Undo-entry note**: the core check proves one mutation and, for the workspace kind, one version and one undo. The
no-workspace kind's single undo entry (StudioDocument's own stack) is proven in the GUI split.
**Split**: MG-1636-gui (studio window slot): `src/gui/midi_recorder.cpp/.h`, transport record settings, and
`tests/gui/test_midi_recording.cpp`.

## Phase 1: Setup

- [ ] T001 Re-read `include/midigenesis/midi/recording.h`, `src/midi/recording.cpp` (`takeToNotes`, `applyTake`) and
  `include/midigenesis/core/region_locks.h` (`regionLockViolations`); no file changes.

## Phase 2: Foundational

- [ ] T002 Add to `include/midigenesis/midi/recording.h`: `enum class TakeMode { Overdub, Replace }`,
  `inline constexpr int kMaxRecordOffsetMs = 500;`, `struct KeepResult { std::size_t added = 0, removed = 0; }`, and the
  declarations of `compensate` and `applyTakeMode` (data-model.md), with comments naming MG-1636.

## Phase 3: User Story 1 - overdub notes land on the beat (P1)

**Independent test**: planted 120 BPM take with notes 40 ms after each click lands on the beats with offset 40.

- [ ] T003 [US1] Implement `compensate(take, offsetMs)` in `src/midi/recording.cpp`: "offset outside 0..500 →
  `record.offset_range`"; on = max(0, on - offset); off = max(on + 1, off - offset); order kept; offset 0 returns an
  equal vector.
- [ ] T004 [US1] Write `tests/core_standalone/overdub_latency_check.cpp` part 1: song 120 BPM 4/4, track with existing
  notes; four captured notes at 40, 540, 1040, 1540 ms; with `compensate(…, 40)` + `takeToNotes(…, map, 1920)` the starts
  are 1920, 2400, 2880, 3360 (±1 tick); with offset 0 each is late by 40 ms (±1 tick) and equals the pre-feature
  placement; offsets -1 and 501 give `record.offset_range`; a note at 10 ms with offset 40 starts at the origin. Count-in case: a take captured with `BeforeOrigin::Drop` (MG-1573) keeps its drop result and the offset
  then moves the kept notes by 40 ms exactly as without a count-in.

## Phase 4: User Story 2 - overdub or replace is one undo step (P1)

**Independent test**: one keep is one workspace version; one undo restores the track exactly.

- [ ] T005 [US2] Implement `applyTakeMode(c, track, notes, mode, spanStart, spanEnd)` in `src/midi/recording.cpp`:
  refusals `record.no_track`, `edit.locked` (track locked; a locked note starting in the span; any
  `regionLockViolations(before, after)` non-empty), `record.empty`, `record.range`, `record.span` (spanEnd < spanStart);
  build `next` from a copy, remove the armed track's notes with start in [spanStart, spanEnd) for Replace, append the
  take with the same id allocation as `applyTake`, assign `c = next` only on success; overdub with the same notes gives a
  song equal to `applyTake`.
- [ ] T006 [US2] Extend `overdub_latency_check.cpp` part 2: replace over bar 2 removes exactly the notes starting in
  bar 2, keeps a note starting in bar 1 and sounding into bar 2, leaves other tracks byte-identical, and reports added
  and removed; overdub keeps all; a locked note in the span, a locked track and a region lock over bar 2 (song with no
  workspace: the classic kind) are refused with `edit.locked` and the song unchanged. A replace whose span holds no existing note
  gives removed 0 and is still one mutation.
- [ ] T007 [US2] Extend part 3 (workspace kind): `WorkspaceService::create` on a temporary store, commit the replace
  keep as one `ChangeKind::ManualEdit` request; `undoState` depth rises by exactly 1; `restore(branch, token,
  undoTarget, ChangeKind::Undo, …)` gives a snapshot whose song equals the pre-take song byte for byte; print
  `overdub_latency_check: OK`.
- [ ] T008 [US2] Register in `tests/playback/CMakeLists.txt` after `core.midi_recording_standalone`:
  `mg_test_program(mg_core_tests overdub_latency_check core_standalone/overdub_latency_check.cpp)`, link `mg_core`,
  `mg_apply_flags`, `add_test(NAME backlog.cap_0229.ac01_overdub_latency_compensated COMMAND mg_core_tests
  overdub_latency_check)`, PASS_REGULAR_EXPRESSION `overdub_latency_check: OK`, TIMEOUT 300.

## Phase 5: Polish

- [ ] T009 Re-configure, build `mg_core_tests`, run `^backlog\.cap_0229\.ac01_` and the reruns; apply planted faults
  (a)-(d) one at a time and confirm each fails; add the honesty-reasons entry for the new driver program
  (`tests/r6/end_user_paths/honesty-reasons.json`) and run `^governance\.(interface_index|r6_test_honesty)$`.

## Dependencies

T001 → T002 → (T003 → T004) and (T005 → T006 → T007) → T008 → T009. US1 and US2 share the test file, so they run in
order; no [P] tasks.

## Implementation strategy

MVP is US1 + US2 together (both are AC-1). The GUI split follows once this lands.
