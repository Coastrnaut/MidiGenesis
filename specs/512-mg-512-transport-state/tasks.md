# Tasks: MG-512 Transport state

**Input**: spec.md, plan.md, data-model.md, contracts/transport.md, research.md
**Tests**: Required (constitution V, test-first). A red-phase log goes to `.autonomy/evidence/MG-512/red-phase-build.log` before the implementation.

## Phase 1: Setup

- [X] T001 Create the evidence folder `.autonomy/evidence/MG-512/` and the research note `docs/round3/research/mg-512-transport-state.md`; register S480 and S481 in `docs/research/sources.json` and `docs/research/source-register.md`

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write the core state-machine tests in `tests/unit/test_transport_state.cpp`: the 4×4 owner-transition matrix, refusals (`transport.bad_owner`, `transport.empty` leaving the state unchanged), the identical play/seek/pause/stop script per owner, clamping (seek <0 → 0, seek > duration → Paused at the end), an inverted loop clears, stale refusal (`transport.stale`), a non-owner release has no effect, `sync` end detection, exactly one `Preempted` per replacement
- [X] T003 [P] Write the Qt-free check `tests/core_standalone/transport_check.cpp` and register `core.transport_standalone` in `tests/CMakeLists.txt` (PASS_REGULAR_EXPRESSION `transport_check: OK`)
- [X] T004 [P] Write the service tests in `tests/qt/test_transport_service.cpp`: claim/load renders, preemption emits `preempted(previous)` before `ownerChanged`, the next PCM read after stop/preemption is all zeros, same-key claim does not re-render, empty composition refused with the previous owner kept, `invalidate(Song)` stops only the song, `invalidateAll` stops any owner
- [X] T005 Build Release, record the red-phase failure (missing headers) in `.autonomy/evidence/MG-512/red-phase-build.log`

## Phase 3: User Story 1 - One transport (P1)

- [X] T006 [US1] Implement `include/midigenesis/core/transport.h` and `src/core/transport.cpp` (`TransportState`, `ownerName`, `playStateName`; position always in [0,duration])
- [X] T007 [US1] Implement `include/midigenesis/qt/transport.h` and `src/qt/transport.cpp` (`TransportService` owning the single `PreviewPlayer`)
- [X] T008 [US1] Rewire `src/gui/mainwindow.{h,cpp}`: create the `TransportService(opt_.audioDevice)`, add `transport()`, keep `player()`, rewrite `togglePlayback`/`stopPlayback`, remove `playerStale_`, invalidate the song on `StudioDocument::changed` and everything on backend change, show the owner in the status message
- [X] T009 [US1] Rewire `src/gui/instrument_preview.{h,cpp}` to claim `InstrumentPreview` (key `track:<id>/program:<p>/mode:<m>/backend:<name>`); `stop()` acts only while it is the owner
- [X] T010 [US1] Rewire `src/gui/composer_workbench.{h,cpp}`: `auditionCandidate` claims `CandidateAudition` and plays, `auditionCurrent` claims `Song` and plays; with no service passed it owns a private logical one
- [X] T011 [US1] Add a studio ownership test to `tests/gui/test_studio.cpp` (preview → main Play: owner song, preview preempted, one owner) and to `tests/gui/test_composer_workbench.cpp` (audition → owner candidate); set `test_studio` RUN_SERIAL in `tests/CMakeLists.txt`

## Phase 4: User Story 2 - Consistent seek/pause/stop (P1)

- [X] T012 [US2] Make the service `seek` past the end pause at the end, `pause` keep the position, and `play` from the end restart at 0, mirrored in `src/qt/transport.cpp`; covered by T002/T004

## Phase 5: User Story 3 - No stale material (P2)

- [X] T013 [US3] Have the studio test edit the document after loading the song: the next Play renders fresh material, and a candidate audition keeps playing through a song edit (`tests/gui/test_studio.cpp`, `tests/gui/test_composer_workbench.cpp`)

## Phase 6: Polish

- [X] T014 Regenerate the UX inventory if the studio widget tree changed (`python -I scripts/ux_inventory.py`), and run `ux.inventory_drift`
- [X] T015 Light checks: Release build, targeted ctest, core preset build and `core.transport_standalone`; logs in `.autonomy/evidence/MG-512/` with a README
- [X] T016 Run `python -I scripts/research_check.py`; commit the scoped feature

## Dependencies

T001 → T002..T004 [P] → T005 → T006 → T007 → T008..T010 → T011..T013 → T014..T016. US2 and US3 rely on the US1 code.

## Parallel examples

T002, T003 and T004 touch different files and can be written in parallel. T009 and T010 are independent panels.

## Implementation strategy

MVP = US1 (single owner). US2 and US3 are rules on the same classes. Optional real validation (speaker output with `--audio-device`) stays owner-pending and is not part of these tasks.

## Phase 7: Convergence

- [X] T017 Show a "stopped: the transport was taken by …" status in `src/gui/instrument_preview.cpp` and `src/gui/composer_workbench.cpp` when `TransportService::preempted` names their owner, with assertions in `tests/gui/test_studio.cpp` per US1/AC1 and FR-007 (partial)
