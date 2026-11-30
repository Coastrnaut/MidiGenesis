# Tasks: MG-296 VisualCore/projectM interchange

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/visual-feed-and-host.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 Record projectM 4.1.8 and GLEW 2.3.1 acquisition (official URLs, licenses, SHA-256, install location outside the repository) in .autonomy/evidence/MG-296/third-party-acquisition.md before any use (FR-013, FR-015)
- [X] T002 Declare the new public API stubs (signatures only) in include/midigenesis/export/visual_feed.h and include/midigenesis/qt/projectm_library.h so tests compile (FR-002, FR-007, FR-009)

## Phase 2: Foundational

- [X] T003 Add CMake wiring: tests/core_standalone/visual_feed_check.cpp target `visual_feed_check` and CTest `core.visual_feed` (every preset) in tests/CMakeLists.txt; stub DLL targets `projectm_stub` and `projectm_stub_incomplete` from tests/stubs/projectm_stub.cpp (Qt builds) (FR-010)
- [X] T004 Add the host tool target `midigenesis_visualhost` in src/visualhost/CMakeLists.txt (links mg_qtsupport + Qt6::Gui; Qt builds only) and the opt-in cache path `MIDIGENESIS_PROJECTM_LIBRARY` / `MIDIGENESIS_PROJECTM_PRESETS` in tests/CMakeLists.txt (FR-010, FR-012)

## Phase 3: User Story 1 - Versioned feed with proven timestamp alignment (P1)

**Independent test**: `cli.av_package` + `oracle.visual_feed_alignment` report 0 mismatches; `core.visual_feed` passes.

- [X] T005 [P] [US1] Write feed tests in tests/core_standalone/visual_feed_check.cpp: frame tiling `start(f) = floor(f * sampleRate / fps)`, `frames` = smallest F with `start(F) >= samples`, cue `sample = round(seconds * sampleRate)` (half away from zero) clamped to `[0, samples - 1]`, `frame = floor(((sample + 1) * fps - 1) / sampleRate), i.e. the frame f with start(f) <= sample < start(f + 1)`, section and beat cue fields, deterministic bytes (FR-002, FR-003)
- [X] T006 [P] [US1] Write negative feed tests in tests/core_standalone/visual_feed_check.cpp: fps 0 and 241, sampleRate outside 8000..192000, zero samples, unknown feed/events version, cue frame inconsistent, existing `visual_feed.json` refused, tampered `preview.wav` hash refused, one-frame audio (FR-004, FR-005)
- [X] T007 [P] [US1] Write the independent stdlib oracle tests/oracles/visual_feed_oracle.py: re-derive frames and cues from the WAV header and visual_events.json with integer arithmetic, compare with visual_feed.json and av_manifest.json alignment points, check hashes; print `alignment ok: frames=F cues=N mismatches=0` (FR-006)
- [X] T008 [US1] Register `cli.av_package` (FIXTURES_SETUP visual_feed_pkg: `midigenesis generate` then `midigenesis av`) and `oracle.visual_feed_alignment` in tests/CMakeLists.txt; capture the red-phase build/test log in .autonomy/evidence/MG-296/red-phase-build.log (FR-006)
- [X] T009 [US1] Implement `visualFeed`, `validateVisualFeed`, `verifyVisualFeedFiles`, `decodeWav16`, `exportVisualFeed` in src/export/visual_feed.cpp (FR-002..FR-005)
- [X] T010 [US1] Add `midigenesis av FILE --dir DIR [--name NAME] [--fps N]` in src/cli/main.cpp (exit 2 usage, 4 parse, 6 export) (FR-002)
- [X] T011 [US1] Confirm historical gates unchanged: `test_visual`, `oracle.visual_fixture`, `oracle.visual_av`, `oracle.visual_av_delayed` pass with tests/fixtures/visual_events_v1.json untouched (FR-001)

## Phase 4: User Story 2 - Drive projectM without projectM (P1)

**Independent test**: in-process stub in `core.visual_feed` and stub DLLs in `test_projectm_loader`.

- [X] T012 [P] [US2] Write driver tests with an in-process stub in tests/core_standalone/visual_feed_check.cpp: per-frame submitted samples equal the feed range, render count, preset `presets[k mod count]` loaded on section cue frames only (last cue in a frame wins), presets locked, frame limit, destroy always called, missing entry point refused before any call, size outside 16..8192 refused (FR-007, FR-008)
- [X] T013 [P] [US2] Write the stub library tests/stubs/projectm_stub.cpp exporting the projectM 4 C entry points plus `mgstub_stats` counters; `MG_STUB_INCOMPLETE` omits `projectm_opengl_render_frame` (FR-007)
- [X] T014 [P] [US2] Write tests/qt/test_projectm_loader.cpp: relative path, missing file, directory, incomplete stub (names missing symbol), complete stub loaded by absolute path drives a feed through `driveProjectM`, SHA-256 equals file hash, version reported (FR-009)
- [X] T015 [US2] Implement `driveProjectM` in src/export/visual_feed.cpp (FR-007, FR-008)
- [X] T016 [US2] Implement `ProjectMLibrary` in src/qt/projectm_library.cpp: `LoadLibraryExW` with `LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32`, absolute path only, all symbols resolved or `projectm.missing_entry_point`, SHA-256, version, `initGlew` (FR-009, FR-010)

## Phase 5: User Story 3 - Observed real projectM integration (P2)

**Independent test**: `ctest -L real-projectm` with the opt-in path; report with non-blank sampled frames.

- [X] T017 [US3] Implement src/visualhost/main.cpp `probe` and `render` (QOffscreenSurface + QOpenGLContext 3.3 core, glewInit, drive frames, glReadPixels of sampled frames every K and the last, SHA-256 and non-blank counts, min/median/p95/max frame ms, report `midigenesis.projectm-run` v1, exit codes per contract) (FR-011)
- [X] T018 [US3] Add `visualhost.probe_refuses_relative` (default suite, exit 2) and opt-in `real_projectm.package` + `real_projectm.render` (LABELS real-projectm, registered only when `MIDIGENESIS_PROJECTM_LIBRARY` is set) in tests/CMakeLists.txt (FR-012)
- [X] T019 [US3] Run the observed integration on this host; store report, logs, library/version/hash facts and frame checksums under .autonomy/evidence/MG-130/real-projectm/ and .autonomy/evidence/MG-296/ (separate from alignment evidence); no quality claims (SC-005, SC-006)

## Phase 6: Polish

- [X] T020 [P] Update docs/guides/visual-bridge.md (feed v1, CLI, loader, host, status: VisualCore not performed, projectM observed run summary) (FR-014)
- [X] T021 [P] Record projectM (LGPL-2.1) and GLEW (BSD/MIT) as optional, user-installed, dynamically loaded, not distributed in docs/licenses/dependencies.json and docs/licenses/THIRD_PARTY_NOTICES.md; keep governance/sbom checks passing (FR-015)
- [X] T022 [P] Add research sources S120 (projectM C API) and S121 (GLEW) to docs/research/sources.json and docs/research/source-register.md, map MG-296 (FR-014)
- [X] T023 Run Debug and Release builds (-j 16, /W4 /WX) and full `ctest --preset windows-msvc-release` plus core-only build and `ctest --preset windows-msvc-core-debug`; store logs in .autonomy/evidence/MG-296/ (SC-002, SC-004)

## Dependencies

Setup -> Foundational -> US1 -> US2 (driver uses the feed) -> US3 (needs loader and driver) -> Polish.
Parallel: T005/T006/T007; T012/T013/T014; T020/T021/T022.

## Implementation strategy

MVP = US1 (feed + alignment test). Then US2 (stubs), then the opt-in observed run (US3).

## Phase 7: Convergence

- [X] T024 Document in specs/296-mg-296-visualcore-projectm-interchange/research.md (R4) and plan.md that the host renders into the default framebuffer of a never-shown QWindow sized to the frame (not a QOffscreenSurface, whose default framebuffer size is not controllable) per plan: offscreen rendering decision (contradicts)
