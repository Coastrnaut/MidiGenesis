# Tasks: MG-407 Render architecture

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/pianoroll-render-contract.md, quickstart.md
**Tests**: requested (constitution V, test-first). Red-phase log before implementation.

## Phase 1: Setup

- [X] T001 Register sources S420-S424 and S429 in docs/research/sources.json and docs/research/source-register.md; write docs/round3/research/render-architecture.md; run `python -I scripts/research_check.py`
- [X] T002 Add `pianoroll` to MG_CORE_MODULES in src/CMakeLists.txt; create include/midigenesis/pianoroll/ and src/pianoroll/
- [X] T003 Create tests/pianoroll.cmake (Qt-free checks, every preset) and include it from tests/CMakeLists.txt

## Phase 2: Foundational

- [X] T004 Declare public headers per contract: include/midigenesis/pianoroll/scene.h, viewport.h, hittest.h, drawlist.h (declarations only, so tests compile)
- [X] T005 Write Qt-free check tests/core_standalone/pianoroll_scene_check.cpp covering US1-US4 (brute-force oracle, hit cases, draw-list determinism/clipping/order, recording backend; one-screen window = 4 bars x 24 pitches; FR-011 single-track view = one active visible layer with all others hidden gives the same hit as the legacy editor rule) and register CTest `core.pianoroll_scene` (PASS_REGULAR_EXPRESSION `pianoroll_scene_check: OK`)
- [X] T006 Write QtTest tests/gui/test_layered_roll_raster.cpp (same command log recording vs QPainter backend; QImage vs replayed QPicture identical; sampled pixels)
- [X] T007 Build with stub implementations and record failing run in .autonomy/evidence/MG-407/red-phase.log

## Phase 3: User Story 1 - Several tracks from one scene (P1)

**Independent test**: `core.pianoroll_scene` scene and query sections.

- [X] T008 [US1] Implement `Scene::build` in src/pianoroll/scene.cpp: skip notes with "duration <= 0" or pitch outside "0..127" (count rejected); errors `pianoroll.duplicate_note_id`, `pianoroll.duplicate_track_id`, `pianoroll.too_many_notes` (> 2,000,000); note.locked = note or track locked
- [X] T009 [US1] Implement `IntervalIndex` (sort by start, pitch, noteId; 64-item blocks with max end; maxDuration lower bound; examined counter) in src/pianoroll/scene.cpp

## Phase 4: User Story 2 - Same scene, same picture (P1)

**Independent test**: draw-list sections of `core.pianoroll_scene` and `test_layered_roll_raster`.

- [X] T010 [US2] Implement viewport mapping (absX, x, y, pitchAtY, firstTickAtX, note rect) in src/pianoroll/viewport.cpp
- [X] T011 [US2] Implement `buildDrawList`, `DrawList::digest`, `execute`, `RecordingBackend` with clipping to [-64, extent+64] and layer/style batching in src/pianoroll/drawlist.cpp
- [X] T012 [US2] Implement `QPainterRollBackend`, `paintDrawList`, `LayeredRollWidget` in src/gui/pianoroll_raster.h and src/gui/pianoroll_raster.cpp (accelerated hook documented in header comment only)

## Phase 5: User Story 3 - Hit testing (P1)

**Independent test**: hit-test section of `core.pianoroll_scene`.

- [X] T013 [US3] Implement `LayerOrder::fromScene` and `hitTest` (ActiveTrackOnly default, AllEditable, front-to-back order, ResizeEnd = min(4, w/2) when w >= 2, editable = layer.editable && !note.locked) in src/pianoroll/hittest.cpp

## Phase 6: User Story 4 - Culling (P2)

- [X] T014 [US4] Use `IntervalIndex::query` for every layer in buildDrawList (no full scans) and assert examined < 10% on the 100k fixture in tests/core_standalone/pianoroll_scene_check.cpp

## Phase 7: Polish

- [X] T015 Build Release (`cmake --build --preset windows-msvc-release -j 16`), run `ctest -R "core.pianoroll_scene|test_layered_roll_raster|test_studio"`, save .autonomy/evidence/MG-407/verification.log (note: Debug not built by the agent per owner speed rules; the lead gate and CI build Debug)
- [X] T016 Core-only build (`windows-msvc-core`, `windows-msvc-core-debug`, -j 16) and `ctest -R core.pianoroll_scene`; append to verification log
- [X] T017 Confirm src/gui/editors.cpp unchanged (`git diff --stat main -- src/gui/editors.cpp` empty) and record in verification log

## Dependencies

Setup -> Foundational (T004-T007) -> US1 -> US2 (needs scene) -> US3 (needs viewport) -> US4 -> Polish.
Parallel: T001 alongside T002-T003; T005 and T006 in parallel (different files).

## Implementation Strategy

MVP = US1 + US2 (scene and same-list raster paint); US3 and US4 complete the contract in the same commit set.

## Phase 8: Convergence

- [X] T018 Add an injectable note bound to `Scene::build(song, maxNotes = kMaxSceneNotes)` in src/pianoroll/scene.cpp and test `pianoroll.too_many_notes` with a small bound in tests/core_standalone/pianoroll_scene_check.cpp per FR-013 (partial)
