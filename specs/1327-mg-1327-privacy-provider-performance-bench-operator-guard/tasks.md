# Tasks: Whole-song bench with proposal hatching and notes that start off screen (MG-1327)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/crossing-bench.md

**Test regex (targeted run)**: `^(backlog\.cap_0041\.ac01_whole_song_hatching_crossing_notes|backlog\.cap_0010\.ac0[1-3]_.*|core\.gate_core_step_dropped_list|governance\.(interface_index|r6_test_honesty))$`

**Shared with**: MG-1296 (same bench files; its declarations and `backlog.cap_0010.*` results unchanged), MG-1357 (same
ledger area, no common file or name).

## Phase 1: Setup

- [x] T001 (waived, not done; independent reader: yes, as "waived", C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 1, kept as reads-g34d-block1.md, sha256 e95547ca30, read at cd0451833d; the owner's answer of 12-30 21:08 on text-only boxes, closeout/owner-answers-gate-17.txt) Write RESUME.md (stage, open tasks) in specs/1327-mg-1327-privacy-provider-performance-bench-operator-guard/RESUME.md (no other task needs the file; the same task of MG-1336 was waived by the lead) Waived by amendments/001.md (ruling 556).

## Phase 2: Foundational

- [X] T002 In include/midigenesis/pianoroll/whole_song_bench.h, change the constructor to `explicit ProductFrameRenderer(const Scene& scene, const ProposalDiff* overlay = nullptr)` (include proposal.h) and keep the pointer; in src/pianoroll/whole_song_bench.cpp `prepare` calls `appendProposalOverlay(list_, *overlay_, order_, vp_, theme_)` after `buildDrawListCached` only when the overlay is set (no overlay: draw list digest unchanged)
- [X] T003 Add `withSustainedNotes(const Composition&, std::size_t count = 16, int bars = 8)` (a copy plus `count` notes of `bars` bars on the song's first track, note k centred on tick `(2k + 1) * endTick / (2 * count)`, distinct pitches) and `benchProposalCandidate(const Composition& base, std::uint64_t seed, std::size_t added, std::size_t removed, std::size_t changed)` (seeded choice over note indices; changed = pitch +1 and start +1 beat) to whole_song_bench.h/.cpp; the stress catalog in src/pianoroll/stress.cpp is not touched

## Phase 3: User Story 1 - the proposal frame on the large song is timed (P1)

**Independent test**: the two `hatched` rows of `whole_song_crossing_check`

- [X] T004 [US1] Add `struct HatchedFrameTimes` (fields of data-model.md: name, width, height, coldMs, warmMs, p50, p95, max, frames, target33 "met" | "missed", overlayMarks, marksByKind added/removed/changed), `measureHatchedFrames(FrameRenderer&, const Viewport&, std::string, int warmFrames = 20)` (each frame = prepare + draw into `PixelBackend`, steady clock, `nearestRankPercentile`) and `hatchedFramesLine` to include/midigenesis/pianoroll/whole_song_bench.h and src/pianoroll/whole_song_bench.cpp; marks counted from Overlay-layer rectangles of the last frame by kind via the proposal entry of each note id
- [X] T005 [US1] Create tests/core_standalone/whole_song_crossing_check.cpp: build the song `withSustainedNotes(makeStressCase("notes100k"))`, the overlay `diffProposal(song, benchProposalCandidate(song, 1327, 1000, 1000, 1000))`, the scene with `Scene::build`; print the `hatched` row with overlay and without (both 20 warm frames, `wholeSongViewport`); fail unless both rows have 20 frames and the overlay row has marks of all three kinds

## Phase 4: User Story 2 - notes and marks that start off screen are drawn (P1)

**Independent test**: the 17 `crossing` lines and the plant's lines

- [X] T006 [US2] Add `crossingWindows(const Scene&, std::size_t count = 16, int zoomFactor = 16)` to whole_song_bench.h/.cpp: window k (0..count-1) at zoom = whole-song zoom with den / zoomFactor (at least 1), `scrollX` placing the left edge at tick `(2k + 1) * endTick / (2 * count)`, 1,600 x 512
- [X] T007 [US2] Add `struct CrossingPresenceReport` (view, expectedNotes, drawnNotes, expectedMarks, drawnMarks, crossingExpected, missing {kind, trackId, noteId, start, end}, failures `bench.missing_crossing` | `bench.missing_note` | `bench.no_crossing_note`, at most 10 examples), `checkCrossingPresence(const DrawList&, const Scene&, const LayerOrder&, const ProposalDiff*, const Viewport&, std::string viewName, bool requireCrossing)` and `crossingPresenceLine` to whole_song_bench.h/.cpp. Reference by a linear scan of every scene item on visible layers and every proposal entry place, using `vp.noteRect` and the rule "rectangle [x, x+w) x [y, y+h) overlaps [0, width) x [0, height)"; never `IntervalIndex::query`. Drawn notes from `drawnNotes(list, scene)`; drawn marks from Overlay-layer `RectCmd.noteId` intersecting the view, matched per place. Missing items with start < `vp.firstTickAtX(0)` are `bench.missing_crossing`, others `bench.missing_note`; `requireCrossing` and crossingExpected == 0 gives `bench.no_crossing_note`
- [X] T008 [US2] In tests/core_standalone/whole_song_crossing_check.cpp, run the product renderer with the overlay on the whole-song view (`requireCrossing` false) and the 16 windows (`requireCrossing` true); every view must pass and each window must report crossingExpected >= 1
- [X] T009 [US2] In the same file, the plant `StartCullPlant : ProductFrameRenderer`: `prepare` calls the product prepare, copies its draw list and removes Ghost, GhostEdge, Active and Overlay rectangles whose note (scene item or proposal place) starts before `vp.firstTickAtX(0)`; `draw` executes the copy (`execute(list, backend)`) and `drawList()` returns it. Run it over the 16 windows; the check passes only if at least one window fails with `bench.missing_crossing` and prints a `missing` example
- [X] T010 [US2] Print `whole_song_crossing_check: OK` only when T005, T008 and T009 expectations hold; otherwise `whole_song_crossing_check: FAIL <n>` with one `FAIL <reason>` per broken expectation

## Phase 5: Polish & Cross-Cutting

- [X] T011 Register in tests/core/CMakeLists.txt next to the `backlog.cap_0010.*` rows: `mg_test_program(mg_core_tests whole_song_crossing_check core_standalone/whole_song_crossing_check.cpp)`, link mg_core, `mg_apply_flags`, `add_test(NAME backlog.cap_0041.ac01_whole_song_hatching_crossing_notes COMMAND mg_core_tests whole_song_crossing_check)` with `PASS_REGULAR_EXPRESSION "whole_song_crossing_check: OK" TIMEOUT 900 RUN_SERIAL TRUE`; re-run `cmake --preset windows-msvc-ninja`
- [X] T012 Add the row `backlog.cap_0041.ac01_whole_song_hatching_crossing_notes<TAB>same test, same sources, runs in test-release<TAB>yes` to tests/governance/gate_core_step/core-step-dropped-tests.tsv in sorted position (as the cap_0010 rows)
- [X] T013 Add a reviewed entry (id `whole-song-crossing-mg1327`, programs `whole_song_crossing_check`, reason: Qt-free bench with an independent geometric reference and a start-only culling plant that must fail) to tests/r6/end_user_paths/honesty-reasons.json; check with `mg_repo_check test-honesty` ("test honesty: OK")
- [X] T014 Confirm no interface-index change (no CLI, MCP, schema literal or studio action); run the interface index with `-DMODE=check` ("0 defects")
- [x] T015 (linux-ci run 52946003357 on main at 9106d3ae71, every test of the list Passed: backlog.cap_0010.ac01 to ac03 no. 649 to 651, backlog.cap_0041.ac01_whole_song_hatching_crossing_notes no. 652, governance.interface_index no. 885, governance.gate_core_step_dropped_list no. 3565, governance.r6_test_honesty no. 4610; lines kept in C:/GIT/MidiGenesis-tmp/closeout/ci-lines-low-1-1231.txt, sha256 858d1774f2; on Windows gate 37, run 20261231T091106Z at 68740bde79, C:/GIT/MidiGenesis-tmp/evidence-backup-g37/test-product.log, sha256 78a706ac24: no. 647 to 650, 883, 4645 Passed; the results stand here instead of in RESUME.md, amendments/001.md; independent reader: met, C:/GIT/MidiGenesis-tmp/closeout/reads-low-1-fixed-1231.md, section MG-1327, sha256 7a7634b9c5, read at 8bac560fe5) Build `whole_song_crossing_check whole_song_bench_check` through the build token and run the regex above through the test token; the MG-1296 rows must still pass; record results in RESUME.md Run so far: gate 22 (test-product.log of 20261230T111809Z) passed cap_0041.ac01, cap_0010.ac01 to ac03, governance.interface_index and governance.r6_test_honesty; governance.gate_core_step_dropped_list runs only in CI. See amendments/001.md: it counts from a later CI run on main.

## Dependencies

T002, T003 → T004 → T005 → T006, T007 → T008 → T009 → T010 → T011..T015. T004, T006 and T007 all edit whole_song_bench.h/.cpp, so none is [P]; T012 and T013 are [P]-safe with each other but come after T011.

## Implementation strategy

MVP is US1 plus US2 together (the acceptance item needs both); US2's plant is required before the gate.

## Phase 6: Convergence

- [X] T016 (gate 22 on b40115a3d4, C:/GIT/MidiGenesis/.claude/worktrees/gate/.autonomy/evidence/MG-1807/20261230T111809Z/test-product.log, sha256 67e8e96f51: backlog.cap_0041.ac01_whole_song_hatching_crossing_notes, no. 648, Passed; its part targetOnRequest: a slow drawing fails with the code only when asked) Let the hatched timing enforce the 33 ms target when asked in an optimized build (`bench.target_missed`), per FR-006 (missing)
- [X] T017 (same log and test, no. 648, Passed; its part presenceRefusals: each code comes alone) Test `bench.no_crossing_note` and `bench.missing_note`, per FR-002 and FR-003 (partial)
