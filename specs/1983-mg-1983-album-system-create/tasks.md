# Tasks: Seam reading with an onset window (MG-1983)

**Input**: plan.md, spec.md, data-model.md, contracts/album-seam-window.md

## Phase 1: Setup

- [ ] T001 Register mode `seamwindow:album_seam_onset_window` in the G147 foreach of tests/core/CMakeLists.txt, its row in tests/governance/gate_core_step/core-step-dropped-tests.tsv and the `album seam-window` entry (cli_only) in tests/cli/studio/parity/parity-map.json

## Phase 2: Foundational

- [ ] T002 Core reading in include/midigenesis/analysis/seam_onset_window.h and src/analysis/seam_onset_window.cpp: schema `mg.seam_onset_window/1`, window "integer 0..480", default HumanizeOptions{}.maxOffsetTicks; onsets within the window of a section start after tick 0 moved to the nearest boundary (earlier on a tie), duration kept, notes on the boundary not counted; frozen seam measures read on the copy; JSON per data-model.md

## Phase 3: User Story 1 (P1)

- [ ] T003 [US1] Command `album seam-window` in src/cli/studio/studio_album_seam_window.cpp (declared in studio_core.h, registered in studio_commands.cpp): --track, --onset-window, --album; errors studio.usage.track, studio.usage.onset_window, ws.album.export_track; side effect read; no frozen-seam pattern in the file
- [ ] T004 [US1] Test mode `seamwindow` in tests/cli/studio/album_g147/album_g147_check.cpp: grid song vs the same song with one onset 12 ticks before the boundary; equal values at the default window, a difference at window 0, -1 and 481 refused, byte-identical rerun, album unchanged
- [ ] T005 [US1] Build through the token and run cli.studio.album_seam_onset_window and core.r6_seam_metrics

## Phase 4: Polish

- [ ] T006 Regenerate catalogues and run governance.interface_index, governance.r6_seam_contract_frozen, core.r6_studio_catalog_schema and cli parity tests

## Dependencies

T001, T002 -> T003 -> T004 -> T005 -> T006.
