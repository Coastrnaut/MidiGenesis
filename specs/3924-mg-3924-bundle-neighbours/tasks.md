# Tasks: Replacing a bundle never touches a neighbour (MG-3924)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/test.md, quickstart.md in this folder
**Tests**: the feature has its named test (`backlog.cap_0502.ac06_replace_keeps_similar_folder`, provisional)

## Phase 1: Setup

- [x] T001 Write the scaffold of tests/core_standalone/bundle_neighbour_check.cpp: MG_TEST_MAIN_ARGS(bundle_neighbour_check, argc, argv) with `<scratch dir>`; a snapshot helper (sorted relative file names to bytes of one folder, links not followed) and a small song built in code (two parts, eight bars)
  Note: Done: tests/core_standalone/bundle_neighbour_check.cpp scaffold (MG_TEST_MAIN_ARGS, snapshot helper, song built in code); commit 43d9d9b6d6.

## Phase 2: User Story 1 - Replacing never touches a neighbour (P1)

**Goal**: every neighbour unchanged at every fault point.
**Independent Test**: the neighbour part of bundle_neighbour_check.

- [x] T002 [US1] In bundle_neighbour_check.cpp: export version A as bundle "song" into `<scratch>/parent` (BundleResult::files are the fault points); make neighbours "song 2", "song.previous-x", "song.partial-x" with two files each (one in a subfolder), and "Song" only when it is not the same folder as "song" (else log "Song: not told apart on this volume"); snapshot them
  Note: Done: neighbours 'song 2', 'song.previous-x', 'song.partial-x' with two files each (one in a subfolder); 'Song' is skipped on this volume (case-insensitive NTFS) and the log says so.
- [x] T003 [US1] For each file of T002 (BundleOptions::failAfterFile) and for failAfterSwap: exportBundle of version B with replace = true fails, "song" still exists, and every neighbour snapshot is unchanged; then one successful replace: snapshots unchanged; log the number of fault points
  Note: Done: one fault per file of BundleResult::files except manifest.json, plus failAfterSwap; every failed replace keeps 'song' and every neighbour; then one successful replace. Deviation (2026-12-22): manifest.json is written after the other files outside the per-file test switch, so it is not a fault point; the swap fault covers that step. 16 fault points logged.
- [x] T004 [US1] Planted fault `touch-neighbour`: append a byte to one neighbour file, the snapshot comparison must report it; restore the file
  Note: Done: planted touch-neighbour reported by the snapshot comparison, file restored.

## Phase 3: User Story 2 - Section clips with colliding names (P2)

**Goal**: two clip folders; the explicit list refused.
**Independent Test**: the clip part of bundle_neighbour_check.

- [x] T005 [US2] In bundle_neighbour_check.cpp: a song with sections "Verse/1" (bars 0-1) and "Verse:1" (bars 2-3); exporter::clipPreview with opt.clips = exporter::sectionClips(c) lists two different `folder=clips/...` values; with opt.clips = {{"Verse/1",1,2},{"Verse:1",3,2}} clipPreview fails and its message contains `duplicate name`; print `bundle_neighbour_check: OK`
  Note: Done: sections 'Verse/1' and 'Verse:1' give folders clips/Verse_1 and 'clips/Verse_1 2'; the explicit list is refused with production.clip_range ... duplicate name.

## Phase 4: Polish

- [x] T006 Register `backlog.cap_0502.ac06_replace_keeps_similar_folder` in tests/core/CMakeLists.txt (mg_core only; scratch under the build tree; PASS "bundle_neighbour_check: OK", TIMEOUT 600) and add a sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv
  Note: Done: tests/core/CMakeLists.txt backlog.cap_0502.ac06_replace_keeps_similar_folder (TIMEOUT 600, scratch under the build tree) and the tsv row after ac05.
- [x] T007 Build mg_core_tests, run the feature test and the touched-area tests (quickstart.md); change src/export/bundle_recovery.cpp or src/export/production_midi.cpp only if T003 or T005 fails, and say which case failed; record outcomes in tasks.md notes
  Note: Done 2026-12-22: run t4 failed only on the test's own manifest.json fault point (fixed in the test, no product change); rerun passes (11/11 of cap_050x and cap_0300.ac01). src/export/bundle_recovery.cpp and production_midi.cpp unchanged.

## Dependencies

T001 -> T002 -> T003 -> T004; T005 after T001 (same file, sequential); T006 -> T007.

## Implementation Strategy

One test file; no product change expected.

## Implementation notes (2026-12-22)

- First run: the fault "after manifest.json" did not fail the replace, because manifest.json (the list of the other files'
  hashes) is written after them outside the bundle's per-file test switch. The test now skips that name; the step after it
  is the swap, which the `failAfterSwap` case covers. 15 file fault points plus the swap. No product change.
- "Song" is not told apart from "song" on this volume (NTFS, case-insensitive folder), so 3 neighbours are checked; the log
  says so.
