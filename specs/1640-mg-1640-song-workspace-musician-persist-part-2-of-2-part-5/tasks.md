# Tasks: Revert an older edit and keep later non-overlapping edits (MG-1640)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/version-revert.md
**Feature test regex**: `^backlog\.cap_0229\.ac05_` (test `backlog.cap_0229.ac05_revert_older_edit_keeps_later`, pass
text `version_revert_check: OK`). Reruns: `^backlog\.cap_0204\.ac04_` (the shared merge) and
`^core\.workspace_service_standalone$`.
**Planted faults** (each must fail the check): (a) revert by restoring the parent snapshot → melody and drums lose
versions 5-6; (b) conflict ignored → the overlapping case writes a version; (c) unsupported-part check skipped → a
tempo change is half reverted; (d) the base-token check skipped and the head token used → the stale case writes.
**Split**: MG-1640-gui (studio window slot): "Revert this version" in the history view and lifting the
`doc.ws.scoped_undo_unsupported` refusal at `src/gui/document.cpp:483`.

## Phase 1: Setup

- [X] T001 (the code written from it builds, g7-build7.log) Re-read `include/midigenesis/pianoroll/scoped_undo.h` and `src/pianoroll/scoped_undo.cpp` (track-missing
  rule at line 101), `include/midigenesis/workspace/document_bridge.h` (`edit`, `token`, `service`) and
  `service.h` (`snapshotAt`, `history`, `historyFrom`); no changes.

## Phase 2: Foundational

- [X] T002 (as include/midigenesis/pianoroll/version_revert.h, moved out of workspace to avoid a module cycle; built, g7-build7.log) Create `include/midigenesis/workspace/version_revert.h` with `struct RevertResult` and `revertVersion(...)`
  exactly as data-model.md, and the refusal codes `ws.revert.version`, `ws.revert.unsupported_part`,
  `ws.revert.conflict`, `ws.revert.nothing` as named constants.

## Phase 3: User Story 1 - revert one old change, keep later ones (P1)

- [X] T003 [US1] (as src/pianoroll/version_revert.cpp, plus a region-lock check before the edit, 9e3de6746d; backlog.cap_0229.ac05 passed, g7-final-1.log) Implement `src/workspace/version_revert.cpp`: caller check (`ActorKind::User` only, else
  `ws.service.not_permitted`); `baseToken == bridge.token()` else `ws.service.stale`; `snapshotAt(version)` and its
  record's `parents` (exactly 1, else `ws.revert.version`); walk `history`/`historyFrom` of the bridge branch in pages of
  1000 until the version is found (else `ws.revert.version`); parent snapshot; unsupported-part comparison in research
  R2's order; scope = every track id in both parent and version; `roll::scopedUndo(parent, version, bridge.score(),
  scope, label)` with the error mapping of research R3; `bridge.edit(song, "Revert version <sequence>")`.
- [X] T004 [US1] (backlog.cap_0229.ac05_revert_older_edit_keeps_later passed, g7-final-1.log) Write `tests/core_standalone/version_revert_check.cpp` part 1 (MemoryWorkspaceStore,
  `WorkspaceService::create`, `DocumentBridge::attach`): song with Bass, Melody, Drums; v4 edits bass, v5 melody, v6
  drums; revert v4 → bass equals the parent of v4, melody and drums equal v6, history size +1, the new version's reason
  names v4, and every earlier version's score hash is unchanged; then same-track case: v4 edits bars 1-4, v5 bars 9-12
  of Melody; revert v4 keeps bars 9-12.

## Phase 4: User Story 2 - overlaps and other refusals (P1)

- [X] T005 [US2] (backlog.cap_0229.ac05_revert_older_edit_keeps_later passed, g7-final-1.log) Extend the check part 2, each case asserting 0 versions added and unchanged hashes: v5 moves a note v4
  added → `ws.revert.conflict` with at least one listed item; v4 changes tempo → `ws.revert.unsupported_part` naming the
  tempo; v4 adds a track → unsupported part; first version and an unknown id → `ws.revert.version`; a version that only locked a track → `ws.revert.unsupported_part` naming locks; a version whose
  score is unchanged (only its attached plan changed) → `ws.revert.nothing`; old token after another edit → `ws.service.stale`; Bass locked after v6 → `ws.service.locked`;
  a region lock over the bars v4 changed → `ws.service.locked`; `Actor::agent("arranger")` → `ws.service.not_permitted`;
  revert of the revert re-applies v4 when nothing overlaps. Print `version_revert_check: OK`.
- [X] T006 [US2] (registered; ctest ran it, g7-final-1.log) Register in `tests/workspace/CMakeLists.txt` beside `core.workspace_service_standalone`:
  `mg_test_program(mg_core_tests version_revert_check core_standalone/version_revert_check.cpp)`, link `mg_core`,
  `mg_apply_flags`, `add_test(NAME backlog.cap_0229.ac05_revert_older_edit_keeps_later COMMAND mg_core_tests
  version_revert_check)`, PASS_REGULAR_EXPRESSION `version_revert_check: OK`, TIMEOUT 300.

## Phase 5: Polish

- [X] T007 (built, g7-build7.log; feature test passed, g7-final-1.log; backlog.cap_0204.ac04 and core.workspace_service_standalone passed, g7-regress.log; plants (a)-(d) each turned it red, g7-plants.tsv; mg_core_tests is already covered in the honesty list; governance.interface_index passed, g7-gov.log) Re-configure, build `mg_core_tests`, run `^backlog\.cap_0229\.ac05_` and the reruns; apply planted faults
  (a)-(d) one at a time and confirm each fails; add the honesty-reasons entry (`tests/r6/end_user_paths/honesty-reasons.json`)
  and run `^governance\.(interface_index|r6_test_honesty)$`.

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 (one test file; no [P] tasks).

## Implementation strategy

MVP is both stories (the overlap refusal bounds the acceptance). GUI split follows.

## Phase 6: Convergence

- [ ] T008 Reach revertVersion (include/midigenesis/pianoroll/version_revert.h:36) from a product entry point (the studio history view "Revert this version" of MG-1640-gui, or a studio CLI command) with a registered tier_gate test through that entry point, or record the feature as core-only until MG-1640-gui and keep it unrecorded, per FR-001..FR-006 and SC-001..SC-004 (missing)

## Gate 4c review (2026-12-25)

- T008 stays open: revertVersion has no product entry point and no tier_gate test through one; the other branch of the task (record core-only until MG-1640-gui) is a lead ledger decision.
