# Tasks: MG-2474 Extends MG-379 Persistent undo

**Input**: `specs/2474-mg-2474-extends-mg-379-persistent-undo/` (plan, spec, research, data-model, contracts/undo-boundaries.md, quickstart)

**Tests**: requested (FR-006). **CTest regex (feature)**: `^backlog\.r8_201\.ac0[12]$`
**Regression regex**: `^core\.workspace_persistent_undo_standalone$|autosave`
**Planted faults** (inside each mode, must be rejected):
- ac01 `merged-boundaries`: the three gestures committed as one `DocumentBridge::edit()` give one undo step, not three.
- ac02 `tempo-kept`: a manual edit with the target's notes but the later tempo has an equal note list and different
  export bytes, and must be detected.

## Phase 1: Setup

- [x] T001 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.r8_201.ac01, 1af310c7ef; read: reads-night-2.md section 28) Register `undo_boundaries_check` (mg_test_program mg_core_tests, mg_core, mg_apply_flags) and tests `backlog.r8_201.ac01`/`backlog.r8_201.ac02` (args `ac01`/`ac02`, PASS_REGULAR_EXPRESSION `undo_boundaries_check: OK (<mode>)`, TIMEOUT 300) in tests/workspace_versions.cmake after the MG-379 block (the program is part of mg_core_tests, which has its honesty entry)
- [x] T002 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.r8_201.ac01, 1af310c7ef; read: reads-night-2.md section 28) Create tests/core_standalone/undo_boundaries_check.cpp with mode dispatch, the in-memory store setup, a restart helper (destroy autosave, bridge, service; `WorkspaceService::open(store)`; `DocumentBridge::attach`) and the `Playable` helper: bytes of `midi::writeSmf(midi::compositionToSmf(c))` and the fields of FR-003, compared by `difference(a, b)`, which names the first field that differs

## Phase 3: User Story 1 - one undo step per gesture after restart (P1)

**Goal**: FR-001, FR-002. **Independent test**: `backlog.r8_201.ac01`.

- [x] T003 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.r8_201.ac01, 1af310c7ef; read: reads-night-2.md section 28) [US1] Mode `ac01`, sync path: `EditAutosave` with a debounce > 0; `completed()` N gestures (N = 1, 3, 10; in the 3 and 10 flushes one gesture is a lock change), `flush()`; restart; `undoState().undoDepth` grows by N; undo N times, after each the song equals the oracle's state before that gesture (notes, locks, plan state) and the kind of the lock step is lock_change; redo N times back to the last state; then undo once and make a new gesture: redo depth is 0 (MG-379 rule kept); every flush also holds gestures that change nothing: they make no version and no step; each undone song equals the target version and the copy held in memory
- [x] T004 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.r8_201.ac01, 1af310c7ef; read: reads-night-2.md section 28) [US1] Mode `ac01`, async path: `setAsyncStore(true)`, `takeDue(now, true)`, answer the job with the bridge's commit, then the same restart and undo/redo assertions as T003
- [x] T005 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.r8_201.ac01, 1af310c7ef; read: reads-night-2.md section 28) [US1] Mode `ac01`, stale refusal: a second service commits to main between `completed()` and `flush()`; the flush is refused; after restart no gesture of that flush is an undo step; also a flush whose store transaction fails (the failing-store wrapper pattern of tests/core_standalone/workspace_autosave_check.cpp) leaves no step of that flush after restart; also a flush in which a later gesture touches the note that was locked before it: refused as a whole, no step after restart
- [x] T006 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.r8_201.ac01, 1af310c7ef; read: reads-night-2.md section 28) [US1] Mode `ac01` planted `merged-boundaries`: the same three gestures through one `edit()`; the step-count assertion must fail on it; print OK only when T003-T005 pass and this is rejected

## Phase 4: User Story 2 - playable identity across turns (P1)

**Goal**: FR-003..FR-005. **Independent test**: `backlog.r8_201.ac02`.

- [x] T007 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.r8_201.ac02, 1af310c7ef; read: reads-night-2.md section 28) [US2] Mode `ac02`: history = person edit (tempo 100) -> assistant commit on a draft branch (agent actor) and the person's approval into main -> second service on the same store changes tempo to 120 and an instrument -> person undoes to each earlier version in turn; after restart and after each undo, `Playable(head) == Playable(target version)` (bytes and dump) and the draft branch head is unchanged
- [x] T008 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.r8_201.ac02, 1af310c7ef; read: reads-night-2.md section 28) [US2] Mode `ac02` planted `tempo-kept`: manual edit with the target's notes and tempo 120; note lists equal, Playable differs; the comparison must report it; print OK only when T007 passes and this is rejected

## Phase 5: Polish

- [ ] T009 Run feature and regression regexes through the test token (quickstart.md) and `^governance\.(interface_index|r6_test_honesty)$`; a defect that the test finds gets its own id (test only)
- [ ] T010 [P] Record the studio window split (piano-roll input to one `completed()` per gesture, src/gui) in the hand-back

## Dependencies

T001 -> T002 -> US1 (T003-T006) and US2 (T007-T008), same file so in sequence -> T009.

## Parallel example

T010 any time. US1 and US2 are separate modes of one file: one developer, sequential.

## Implementation strategy

MVP: US1. No split needed (~2 h).
