# Tasks: MG-3007 Originality screen: clips, detail, note source

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/screen-detail.md

**Feature regex**: `^backlog\.mg_3007\.ac0[1-4]_`

**Regression regex**: `^(core\.r6_screen|mcp\.r6_screen|cli\.r6_studio_screen|cli\.screen_|cli\.r6_studio_export_originality|core\.r6_studio_catalog_|governance\.interface_index)`

**Planted faults** (`backlog.mg_3007.ac01_planted`, PASS `screen_detail_check: OK planted [(]6 rejected[)]`): a clip note snapped to the 480 grid; a hand-off track dropped from a clip; the margin missing; a wrong `shared`; a wrong section in `context`; a wrong `note_source.sha256`.

**Split**: MG-3007a = Phases 2 and 4-5 (detail, note source); MG-3007b = Phase 3 (clips). GUI play buttons: studio window slot.

## Phase 1: Setup

- [ ] T001 Add fixtures `tests/fixtures/screen_modes/handoff_song.mgl` (a reference phrase split between a flute and a violin track, notes off the grid by 7 and 13 ticks, a chorus section at bars 17-20) and `handoff_refs.json` (`midigenesis.screen_references/1`, one source, one background piece), and list both in `tests/fixtures/screen_modes/README.md`

## Phase 2: Foundational

- [ ] T002 Add `bool detail = false; Json noteSource;` to `ScreenOptions`, the `ScreenClip` struct, `screenClips` and `validateScreenDetail` declarations in `include/midigenesis/analysis/originality_screen.h` (Qt-free)
- [ ] T003 Create `tests/core_standalone/screen_detail_check.cpp` (modes clips, handoff, detail, note-source, planted) and register five `backlog.mg_3007.*` tests in `tests/originality_screen.cmake` with PASS patterns `screen_detail_check: OK <mode>`

## Phase 3: User Story 1 - clips (P1)

**Independent test**: `ctest -R "^backlog\.mg_3007\.ac0[12]_"`

- [ ] T004 [US1] Implement `screenClips` in `src/analysis/originality_screen.cpp`: per kept passage (combined `spans.entries` song/reference places; top mode `passage` with `located: true`), range = [start_tick - margin bars, end_tick + margin bars] "cut at the song edges", every note of each listed track overlapping the range copied as stored (onset, length, pitch, velocity), one clip track per listed track under its name, tempo map and key copied; margin "0..4 bars, default 1"; reference side from `ScreenSource::score`, or its lines without it; names `passage-NN-song.mid` / `passage-NN-reference.mid`
- [ ] T005 [US1] Add `clips` (dir), `clip_margin` (0..4) and their catalog entries to `src/cli/studio/studio_screen.cpp` (`cmdScreen` line 121, `screenCatalog` line 160): refusal `studio.usage.clips` exit 2 for a bad margin or a margin without clips; every clip target checked before any write and refused with `studio.output.exists` exit 7 without `--overwrite` (the pattern of `writeAll` in `src/cli/studio/studio_album_cues.cpp` line 80), then written with `inv.writeOutput`; `clip` {file, sha256, tracks, margin_before, margin_after} added to each passage entry
- [ ] T006 [US1] Fill modes clips and handoff of `tests/core_standalone/screen_detail_check.cpp`: both tracks present, off-grid onsets exact, one bar of margin each side, the edge-cut margin count
- [ ] T007 [US1] Add case `clips` to the loop at `tests/cli/CMakeLists.txt` line 1455 and to `tests/cli/studio/screen/screen_modes.cmake`: files written, sha256 equal to the report, refusal without `--overwrite`, output without `--clips` equal to before

## Phase 4: User Story 2 - detail beside the count (P2)

**Independent test**: `ctest -R "^backlog\.mg_3007\.ac03_"`

- [ ] T008 [US2] With `detail` in `src/analysis/originality_screen.cpp` (rows lines 384-400, match JSON lines 430-458): per match `shared` (unweighted count of reference-line n-grams present in the song track, so `shared / reference n-grams = overlap`), `commonness` {status "computed", weighted_overlap} or {status "absent", reason "no background corpus"}, `context` {song: {section, bars}, reference: {bars}} or {located: false, reason}; section from the song's stored sections at the passage's first note, else "no section"
- [ ] T009 [US2] Add `detail` (bool) and its catalog entry in `src/cli/studio/studio_screen.cpp`; with it, `note_source` = {kind "project", branch, revision} from the snapshot
- [ ] T010 [US2] Fill mode detail of `tests/core_standalone/screen_detail_check.cpp`: count, passage, commonness and "chorus, bars 17-20" on the fixture; reports without `detail` byte-identical to the branch-base report of `tests/fixtures/r6_screen`

## Phase 5: User Story 3 - note source of the delivered MIDI (P2)

**Independent test**: `ctest -R "^backlog\.mg_3007\.ac04_"`

- [ ] T011 [US3] Add `bool originalityScreenDetail = false;` to `BundleOptions` in `include/midigenesis/export/package.h` (line 206); in `src/export/package.cpp` lines 1601-1608, when set, screen `heard` (line 1405) and pass `noteSource` {kind "bundle", file "full.mid", sha256 of `fullBytes` (line 1473), screened: heard track names, left_out: muted track names, empty when muted tracks are not excluded}
- [ ] T012 [US3] Add `--originality-screen-detail` in `src/cli/studio/studio_album_export.cpp` (lines 214-217, 371-374): valid only with `--originality-screen`, else `studio.usage.originality_screen` exit 2
- [ ] T013 [US3] Fill mode note-source of `tests/core_standalone/screen_detail_check.cpp`: a bundle without muted tracks names `full.mid`, its sha256 equals the written file, the muted track is left out; a bundle without the option is byte-identical

## Phase 6: Polish

- [ ] T014 Implement `validateScreenDetail` (recomputes `shared`, context and clip contents) and fill mode planted with the six faults in `tests/core_standalone/screen_detail_check.cpp`
- [ ] T015 [P] Regenerate `tests/resources/generated/reference/cli/command-catalog.md`, `cli-reference.md`, `parity-report.md` and `tests/cli/studio/parity/parity-map.json` for the new parameters; run the feature and regression regexes

## Dependencies

T001-T003 first; US1 (T004-T007) and US2 (T008-T010) are independent; US3 (T011-T013) needs T008; T014 needs T004 and T008; T015 last.

## Parallel examples

T004 and T008 touch different functions of one file, so run them one after the other; T006/T007 and T012 touch different files and can run beside each other.

## Implementation strategy

MVP = MG-3007a (detail and note source), then MG-3007b (clips).
