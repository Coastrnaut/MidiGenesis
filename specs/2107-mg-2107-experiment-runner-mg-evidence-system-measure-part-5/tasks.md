# Tasks: Region Lock panel and studio lock CLI agree (MG-2107)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md
**Tests**: requested by the acceptance (CTest `backlog.cap_0492c.ac01_region_lock_panel_cli_golden`).

## Phase 1: Setup

- [ ] T001 Read editLock/lockParams/lock catalogue entries in src/cli/studio/studio_edit.cpp, the option-to-param mapping in src/cli/studio/studio_core.cpp, RegionLockPanel (src/gui/region_lock_panel.cpp), the parity map and its checker's golden mode (tests/cli/studio/parity/), and the in-memory studio harness (tests/cli/studio/edit/studio_edit_core_check.cpp)

## Phase 2: Foundational

- [ ] T002 Pass `--scope` (and `--section` if not yet passed) into params in src/cli/studio/studio_core.cpp

## Phase 3: User Story 1 (P1) — every panel lock has a matching command with the same result

**Independent test**: the acceptance Qt golden.

- [ ] T003 [US1] In src/cli/studio/studio_edit.cpp editLock `--kind region` add: read `scope` (section|track|chord|note|range, default range); section resolves `--section LABEL` like `--kind section` (the existing lookup and message); build RegionLockRequest {scope, section index, startBar, endBar, tracks, reason} and add through arrange::regionLockFor/addRegionLock as today; extend lockParams() with `scope` (enum section, track, chord, note, range) and describe `section` for region locks; update the lock add summary/help text
- [ ] T004 [US1] Create tests/gui/test_region_lock_cli_golden.cpp: one song with sections and two tracks, loaded in a StudioDocument (panel) and in an in-memory workspace (studio CLI through st::run with a test host as in studio_edit_core_check.cpp); five adds (section, track, chord, note, range) by setting the panel's widgets (regionLockScope, regionLockSection, regionLockStartBar, regionLockEndBar, regionLockTrack, regionLockReason) and pressing regionLockAdd, and by `studio lock add --kind region --scope ...`; then five removes (regionLockList selection + regionLockRemove vs `studio lock remove --kind region --lock ID`); compare `id|scope|start|end|tracks|kinds|reason` lines after every step
- [ ] T005 [US1] In tests/qt/CMakeLists.txt link mg_studio_cli for test_region_lock_cli_golden and register `backlog.cap_0492c.ac01_region_lock_panel_cli_golden` (offscreen environment as the other backlog Qt tests, TIMEOUT 300)
- [ ] T006 [US1] In tests/cli/studio/parity/parity-map.json make `lock add` and `lock remove` kind `seam` (seam text naming arrange::addRegionLock / arrange::removeRegionLock, gui hop src/gui/region_lock_panel.cpp with its calls, golden true); add Qt-free golden cases `lock add` (region lock of each scope through studio::run vs arrange::addRegionLock on an equal fixture) and `lock remove` to modeGolden in tests/cli/studio/parity/parity_check.cpp

## Phase 4: User Story 2 (P2) — wrong combinations are refused with nothing written

**Independent test**: refusal cases in the golden and the studio edit check.

- [ ] T007 [US2] In src/cli/studio/studio_edit.cpp refuse: section with bars or tracks, section without `--section`, track/note without `--tracks`, chord with `--tracks`, non-section without both bars, unknown scope; add these refusals (head revision unchanged) to tests/gui/test_region_lock_cli_golden.cpp

## Phase 5: Polish

- [ ] T008 Update the `studio lock add` row in docs/cli/README.md; regenerate generated references and the parity report with cmake/regen_generated.cmake (never by hand)
- [ ] T009 Re-run `cmake --preset windows-msvc-ninja`; build mg_studio_tests, mg_core_tests, midigenesis_ws through the build token; run the acceptance test, `governance.r6_cli_parity`, `cli.r6_parity_golden`, the studio CLI suites and `ctest --preset agent-ninja-product` once at the end

## Dependencies

Setup → Foundational → US1 → US2 → Polish.

## Parallel opportunities

T004/T005 (Qt test) and T006 (parity map) are disjoint files once T003 lands.

## Implementation strategy

MVP = US1; US2 adds the refusals. Commit after each phase.
