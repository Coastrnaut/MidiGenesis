# Tasks: MG-1626 a region merge names what only partly overlaps the region

**CTest regex**: `^backlog\.cap_0227\.ac01_partial_overlap_detected$`
**Area regex**: `^(backlog\.cap_0227|ws\.merge_song_parts|core\.workspace_selective_merge|core\.workspace_merge_conflicts|core\.r6_semantic_merge|cli\.|mcp\.)`
(existing merge checks may compare whole `left_out` lists; a fixture with a region and a held note needs its expected list
updated, never the rule loosened)

**Planted faults** (local, reverted before any commit; each must make the test fail):
- `planted-notes-only`: chords and sections are not checked -> the chord and section entries are missing.
- `planted-unchanged-named`: the `i != c` test is dropped -> an unchanged overlapping note is named.
- `planted-end-inclusive`: the end test uses `>=` -> note D (changed, ends exactly where the region starts) is wrongly named.
- `planted-cut-at-end`: an inside note is cut to the region end -> SC-002 length check fails.

## Phase 1: Setup

- [x] T001 Merge main into the slot branch; build Release with the build token

## Phase 2: User Story 1 - Learn what overlaps the region only partly (P1)

**Independent test**: planted base, current and alternative songs; region bars 5-8; partial note, chord and section named;
unchanged overlap not named; inside note taken whole.

- [x] T002 [US1] src/workspace/selective_merge.cpp: add `bool overlapsRegion(const MergeScope& sc, Tick start, Tick length)`
  next to `inRegion` (line 219): `sc.begin && start < *sc.begin && start + std::max<Tick>(length, 1) > *sc.begin`
- [x] T003 [US1] src/workspace/selective_merge.cpp notes loop (657-687): where `!in && !leftRemovedTrack` continues, first
  push `{"note:" + std::to_string(id), "partial_overlap"}` to `out.leftOut` when `i != c`, the incoming or current note's
  track is in scope, and any side's note `overlapsRegion(start, duration)`
- [x] T004 [US1] same file, chords loop (693-701, `scope.chords`) and sections loop (703-712, `scope.sections`): for keys
  not in the region, push `chord:<t>` / `section:<bar>` with `partial_overlap` when `i != c` and any side overlaps (chord
  `duration`; section `barToTick(bar + bars) - barToTick(bar)`); entries are sorted with the rest at line 868
- [x] T005 [US1] include/midigenesis/workspace/selective_merge.h:69-71: add `partial_overlap` to the reasons in the comment
- [x] T006 [US1] Create tests/core_standalone/partial_overlap_check.cpp (header "MG-1626 backlog.cap_0227.ac01_partial_overlap_detected";
  MemoryWorkspaceStore; base song 12 bars; alternative changes: note A (starts bar 4, lasts 2 bars) pitch, chord at bar 4
  (lasts 2 bars) symbol, section starting bar 3 (4 bars) energy, note B (starts bar 7, lasts 4 bars) pitch; note C
  (starts bar 4, sounds into bar 5) unchanged; note D (starts bar 4, lasts exactly 1 bar, ends at the region start) pitch
  changed; note E (starts bar 4, sounds into bar 5, inside a time lock of the current version) pitch changed; stage region
  bars 5-8 with chords and sections): `left_out` contains note:A, note:E (once), chord:<bar 4 tick>, section:3, all
  `partial_overlap`, and neither note:C nor note:D; note A unchanged in `proposed`; commit, note B
  keeps its 4-bar length; same merge with region bars 1-12 has no partial_overlap entry; print `partial_overlap_check: OK`
- [x] T007 [US1] tests/workspace_alternatives.cmake after line 45: `mg_test_program(mg_core_tests partial_overlap_check
  core_standalone/partial_overlap_check.cpp)`, link mg_core, `mg_apply_flags`, `add_test(NAME
  backlog.cap_0227.ac01_partial_overlap_detected COMMAND mg_core_tests partial_overlap_check)`, PASS_REGULAR_EXPRESSION
  "partial_overlap_check: OK", TIMEOUT 300

## Phase 3: Polish

- [x] T008 (decision 494: planted runs not made) Run the CTest regex and the area regex through the test token; apply each planted fault, confirm failure, revert
- [x] T009 Report

## Dependencies

T001 -> T002 -> T003, T004 -> T005 -> T006 -> T007 -> T008 -> T009.

## Strategy

About 1.5 h, one slot. Qt-free; offline; no provider, spend or metric rows. Song kinds: workspace songs.
