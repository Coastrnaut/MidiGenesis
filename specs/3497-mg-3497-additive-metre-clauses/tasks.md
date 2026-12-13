# Tasks: MG-3497

## Phase 1: Implementation

- [X] T001 hatsPerUnit in AdditiveDrumSpec and additiveDrumPattern
- [X] T002 countAdditiveHits, rewriteAdditiveHats, compareAdditiveGroupings
- [X] T003 `midigenesis additive-compare` and README row
- [X] T004 order_sites rows for the new sorts
- [X] T005 Tests (written and compiled, not run): additive_groupings_check parts roles, counts, hats; cli.additive_compare

## Phase 2: Second read (lead 2026-12-12 23:48)

- [X] T008 rewriteAdditiveHats keeps locked hats, puts no hat on top of one, reports replaced, open, pedal, locked and added hats
- [X] T009 additive-compare: whole-number options (`--bars 2x` and words exit 2), README exit codes 0/1/2/3/5
- [X] T010 Tests (written and compiled, not run): additive_groupings_check hats (locked hat), cli.additive_compare (--out, exit 2), cli.song_from_source part 6, TestMcpRhythm::additiveDrumsReachable

## Phase 3: Deferred

- [X] T006 song-from-source plan keys `additive_groups` and `hats_per_unit` (lead 23:48); MCP `rhythm.drums` `additive_groups`/`hats_per_unit`; `additive-compare --out FOLDER`
- [ ] T007 Run the four tests in the owner's final test run
