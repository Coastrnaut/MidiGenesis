# Tasks: MG-518 Playback cache

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/render-cache-api.md, quickstart.md
**Tests**: required (test-first; red-phase log in `.autonomy/evidence/MG-518/`).

## Phase 1: Setup

- [X] T001 Register S541 (Ableton Live 12 manual 38.1.4 Track Freeze) and S542 (Qt QCache) in docs/research/sources.json, docs/research/source-register.md and the MG-316 review inventory; note in docs/round3/research/mg-518-playback-cache.md

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write tests/unit/test_render_cache.cpp: key differs for note, program, tempo, mute, title, preview trim, instrument, sample rate, region and scope (FR-001, FR-002, SC-002); hit returns the same immutable buffer (FR-003); an empty instrument id (backend without a stable name) is never cached (analysis C1)
- [X] T003 [P] Write tests/core_standalone/render_cache_check.cpp and register `core.render_cache_standalone` in tests/CMakeLists.txt (FR-009)
- [X] T004 Record the red-phase build (render_cache.cpp held out) in .autonomy/evidence/MG-518/red-phase-build.log
- [X] T005 Implement include/midigenesis/export/render_cache.h and src/export/render_cache.cpp: "bytes <= maxBytes at all times", LRU eviction, refusal of invalid key / empty / oversize buffer, scope/prefix/instrument invalidation, mutex-guarded stats

## Phase 3: User Story 1 - play again without waiting (P1)

- [X] T006 [US1] Test in tests/qt/test_transport_cache.cpp: song, then candidate, then song again performs no second render, `cacheHits()` increases, PCM identical (SC-001)
- [X] T007 [US1] Add `PreviewPlayer::loadBuffer` (include/midigenesis/qt/playback.h, src/qt/playback.cpp); TransportService owns the cache, keys by owner scope, counts `renderCount`/`loadCount`/`cacheHits` (include/midigenesis/qt/transport.h, src/qt/transport.cpp)
- [X] T008 [US1] `measureTrackMeters` takes an optional cache (scope `stem:<id>`); MeterService passes the transport cache and uses `loadCount()` as generation (src/export/meters.cpp, src/qt/meters.cpp); test second measure hits

## Phase 4: User Story 2 - never stale after an edit (P1)

- [X] T009 [US2] Test: an edited composition misses and re-renders; a backend with another name misses (tests/qt/test_transport_cache.cpp); existing test_studio/test_track_mixer edit expectations unchanged
- [X] T010 [US2] MainWindow: document change drops `song` and `stem:` entries; instrument backend change clears the cache (src/gui/mainwindow.cpp)

## Phase 5: User Story 3 - provider proposals separate (P1)

- [X] T011 [US3] Test: proposal entries never satisfy a song key; `invalidatePrefix("candidate:")` removes only candidates (tests/unit/test_render_cache.cpp); workbench generate/revise/approve/load plan drop candidate entries (tests/gui/test_composer_workbench.cpp)
- [X] T012 [US3] ComposerWorkbench drops `candidate:` entries in loadPlanText, generateProposals, reviseSelected, approveSelected (src/gui/composer_workbench.cpp)

## Phase 6: User Story 4 - bounded memory (P2)

- [X] T013 [US4] Test LRU order, byte bound under a randomized 1,000-operation sequence, oversize refusal, setMaxBytes shrink, 4-thread concurrent find/insert consistency (SC-004, FR-006, FR-008) in tests/unit/test_render_cache.cpp

## Phase 7: Polish

- [X] T014 Release build -j 16, targeted ctest (render_cache, transport, meter, track_mixer, test_studio, composer_workbench, instrument) and checks (governance/docs/ux/research); core-only build and ctest; logs in .autonomy/evidence/MG-518/
- [X] T015 Write .autonomy/evidence/MG-518/README.md

**Optional real validation**: none needed (no device behaviour changes).

## Dependencies

T001 independent. T002-T004 before T005. T005 before T006-T013. T007 before T008-T010.
