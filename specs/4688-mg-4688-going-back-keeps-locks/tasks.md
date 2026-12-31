# Tasks: Restore, undo and redo never change locked material (MG-4688)

**Input**: `specs/4688-mg-4688-going-back-keeps-locks/` (spec.md, plan.md, research.md, data-model.md,
contracts/going-back-refusal.md, quickstart.md)

**Tests**: requested by the spec (every FR has a planted-fault test).

## Phase 1: Setup

- [X] T001 Merge the current integration tip into the feature branch; create tests/core_standalone/workspace_lock_going_back_check.cpp with an empty `MG_TEST_MAIN(workspace_lock_going_back_check)` and register `core.workspace_lock_going_back` in tests/workspace/CMakeLists.txt next to `core.workspace_lock_override_actor` (:78-82), PASS_REGULAR_EXPRESSION "workspace_lock_going_back_check: OK"; re-run `cmake --preset windows-msvc-ninja`

## Phase 2: Foundational

- [X] T002 Add `GoingBackOverride` to `LockStep` in include/midigenesis/workspace/lock_rule.h:29-34 (comment: command line with the override, MG-1226) and treat it like `GoingBack` in `locksMayChange` and the heard-as-before skip in src/workspace/lock_rule.cpp:117 and :144, and in src/workspace/service.cpp:643; behaviour unchanged so far

## Phase 3: User Story 1 - Restoring an old version keeps what the person locked (P1) MVP

**Independent test**: `ctest -R "^core\.workspace_lock_going_back$"` restore cases.

- [x] T003 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: workspace_lock_going_back_check.cpp:67-90; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 918 Passed; "run red first" has no log) Write the restore cases in tests/core_standalone/workspace_lock_going_back_check.cpp: r1 N=A, r2 N=B, r3 lock N; `restore(r1)` as `Actor::user()` → `ws.service.locked`, head r3, version count unchanged, N=B locked (FR-001); unlock (r4) then restore r1 → stored, N=A (US1.2); restore of a version differing only in unlocked material and extra locks → stored (US1.3); run red first
- [X] T004 [US1] In `checkLockRule` (src/workspace/lock_rule.cpp:116-150) stop using `delta.exempt()` for `LockStep::GoingBack`; when `delta.changed()` and step is `GoingBack`, check `orch::lockViolations(before, withLockMarksOf(after, before))` (with the listening-aids copy as now) and refuse `ws.service.locked`; `GoingBackOverride` keeps the exemption
- [X] T005 [US1] In `WorkspaceService::prepare` (src/workspace/service.cpp:627-664) choose `LockStep::GoingBackOverride` when `lockOverrideUsed` is true (computed at :655); pass it to `checkLockRule` (:663)
- [X] T006 [US1] Message per contracts/going-back-refusal.md in src/workspace/lock_rule.cpp ("going back would change locked material: <material>; unlock it first, then go back; nothing was stored", owner wording, list it in the commit message); add the message case to the new test (FR-006)

## Phase 4: User Story 2 - Undo and redo never cross a lock (P1)

**Independent test**: same ctest name, undo/redo cases.

- [X] T007 [US2] Stale-undo case in tests/core_standalone/workspace_lock_going_back_check.cpp: r1 N=B unlocked; r2 the person restores r0 (N=A locked); `undo` via `restore(..., ChangeKind::Undo)` with the undo top → `ws.service.locked`; `undoState` unchanged; undo again → same refusal (FR-002)
- [X] T008 [US2] Stale-redo case in the same file: r1 N=A locked; r2 restore with `Actor::cli(true, CliDriver::Script)` to a version where N=B unlocked; person undo (stored, N=A locked); person redo → `ws.service.locked`, redo top unchanged (FR-003)
- [X] T009 [US2] Lock-only case in the same file: r2 edit, r3 lock N only; undo and redo of r3 both stored (FR-004)
- [X] T010 [US2] Flip the studio-person combined restore in tests/core_standalone/workspace_lock_override_actor_check.cpp:168-173 to expect `ws.service.locked` with head unchanged, keep the script-with-override restore (:174-177) expecting success and author `script:lock-override`; comment names MG-4688 superseding MG-1226 FR-007 for interactive callers (FR-005)
- [X] T011 [US2] Studio reason text: extend tests/gui/test_refused_edit_told.cpp with an undo over a locked note built as in T007, asserting `undoRefused` carries "Nothing was undone:" and the locked material (offscreen)

## Phase 5: User Story 3 - The history gate catches any lock bypass on the way back (P2)

**Independent test**: `ctest -R "^core\.workspace_history_integration_standalone$"`.

- [X] T012 [US3] In tests/core_standalone/workspace_history_integration_check.cpp: in the undo/redo (:228-236) and restore (:237-246) cases accept `ws.service.locked` with an unchanged store and count it in `k.lockRefused`; replace the main-only invariant (:443-445) with: every note locked on any branch head before the step keeps pitch and lock unless the step was a lock change; a locked note that disappears fails; print the going-back refusal count and require it > 0 over 200 seeds (FR-007)

## Phase 6: Planted faults and polish

- [ ] T013 Planted faults, one at a time, each restored: (a) `GoingBack` uses `delta.exempt()` again → T003/T007/T008 and T012 red (FR-001..003, FR-007); (b) `GoingBack` refuses any lock delta → T009 red (FR-004); (c) override mapped to `GoingBack` → T010 script case red (FR-005); (d) message without material → T006 red (FR-006); record outcomes in the commit message
- [x] T014 (`closeout/box-verdicts-g14.md`, outside reader at b8af58b861; all 59 `core.workspace_*` tests, the studio edit and lock suites and the product guards green in gate 14, MG-1807 run 20261228T230637Z, test-product.log sha256 a774eb993d, 5439 passed) Targeted tests per cycle-time rule 2: `ctest -R "^core\.workspace_"`, the studio edit suites that use `--allow-lock-override` (tests/cli/studio/edit, tests/cli/studio/core), and `ctest --preset agent-ninja-product` because tests/ and CMake changed — Lead 2026-12-25: the agent skips `agent-ninja-product`; the joiner's check and the batch gate run the product guards. The box stays open until the gate log exists.
- [X] T015 Run quickstart.md and the part's user-path test: the studio offscreen, lock a note, restore an older version from history, read the refusal line the person sees

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007..T011 → T012 → T013 → T014 → T015.

## Parallel opportunities

T010 (override check) and T011 (studio test) touch different files from T007-T009 and may be written in parallel [P]
once T005 is in.

## Implementation strategy

MVP is US1 + US2 (T001-T011): the rule change closes all three paths at once. US3 hardens the gate.

## Phase 7: Convergence

- [X] T016 Make the history gate check every locked note on every branch head before each step (unchanged unless the step was a lock change or an override going back) and require at least one going-back lock refusal over the 200 seeds, seeding a reachable case if needed, per FR-007 (partial)
- [X] T017 Match chords by place and content in `withLockMarksOf` and in the lock keys (src/workspace/lock_rule.cpp); cases in tests/core_standalone/workspace_lock_going_back_check.cpp `checkChords`: undo and redo of an added chord, undo of a deleted chord, add and delete in front of a locked chord with another chord behind it, a moved locked chord refused (FR-004; research recheck 2026-12-25)
- [X] T018 Message by kind (FR-006): restore "unlock it first, then restore again"; undo and redo name Edit > Restore version... (src/workspace/service.cpp after checkLockRule); `checkRestore` and `checkStaleUndo` assert the texts
- [ ] T019 Plant: chords matched by number again (`after.chords[i].locked = before.chords[i].locked` and "chord:I" keys) → `checkChords` red; restore → green (C:/GIT/MidiGenesis-tmp/spec-handover/mg-4688/plant-chords.md)
- [ ] T020 A locked chord changed while it stays locked keeps its key: an unmatched locked chord of `after` takes an unmatched locked chord of `before`, same start first, then the next in order (src/workspace/lock_rule.cpp pairChords, research second read 2026-12-26); case in `checkChords`; run `core.lock_rule` (tests/core_standalone/lock_rule_check.cpp) and `test_classic_lock_rule` (chord rows); plant: content match only again -> lock_rule red
- [X] T021 A locked chord is named by its symbol and bar in the refusal (`materialText` in src/workspace/lock_rule.cpp; `checkChords`), and `lockNames` still holds the locked chords, which left `lockKeys` (`lockText` in tests/core_standalone/run_send_gate_check.cpp)

## How to go on (2026-12-27)

See "How to go on" in the tasks of MG-4707: these ids are one part.

## Where the ticks come from (2026-12-28)

Logs in C:/GIT/MidiGenesis-tmp/slot4-next: `lw-named15-test.log` (853f22313b, 84 of 84) and `lw-areas12-test.log` (2a54df7c13, 614 of 615; the one red is
`ux.inventory_drift`). T001 to T018: `core.workspace_lock_going_back`, `core.workspace_lock_override_actor`, `core.workspace_history_integration_standalone`,
`test_refused_edit_told` (T011 `undoOverALockedNoteTold`, T015 `restoreOverALockedNoteTold`); T021 also `core.run_send_gate`.
Open: T003 (no log shows its red run; it comes with plant (a) of T013), T013, T019 and T020 (plants), T014 (gate).
