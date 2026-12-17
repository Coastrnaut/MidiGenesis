# Tasks: Song factory listen-first picks (MG-3664)

**Input**: specs/3664-mg-3664-factory-play-first (spec, plan, research, data-model, contracts/pick.md)
**Tests**: requested (SC-001..SC-004)

## Phase 1: Setup

- [ ] T001 Add `src/orchestration/factory_picks.cpp` to the mg_core sources in src/CMakeLists.txt (the same list as factory_notes.cpp)

## Phase 2: Foundational

- [ ] T002 Declare `PickResult pickPlayFirst(const std::string& runDir, int count)` and `kPicksSchema = "mg.factory.picks/1"` in include/midigenesis/orchestration/factory_picks.h

## Phase 3: User Story 1 - Pick the songs to play first (P1)

**Independent test**: a planted 30-song run with pick count 5 gives the pinned cells in the pinned order, twice (SC-001).

- [ ] T003 [US1] Implement candidate gathering in src/orchestration/factory_picks.cpp: direct subfolders sorted by name, checkRecord clean, state `delivered`, facts from the latest `scores` step and the header brief, "unknown" for missing facts (FR-001, FR-002)
- [ ] T004 [US1] Implement `farthest-point/1` in src/orchestration/factory_picks.cpp: distance min(1,|Δbpm|/40) plus 1 per differing family, metre, scale and feel; the first pick is the lowest cell; ties go to the lower cell (FR-003)
- [ ] T005 [US1] Write the copies `NN - song CCCC - TITLE.mid` (TITLE keeps letters, digits, spaces, `-` and `_`, every other character becomes `_`, cut to 60 characters, "untitled" when empty), `READ ME.txt` with the three fixed sentences, `0 Play first.m3u8` (`#EXTM3U` first) and picks.json in src/orchestration/factory_picks.cpp (FR-005, FR-007)
- [ ] T006 [US1] Add `factory pick RUN [--count N]` to src/cli/factory_cli.cpp (usage line, dispatch, exit 5 for factory.pick_*, 3 for io, 2 for usage) (FR-009)
- [ ] T007 [US1] Write tests/core/test_factory_picks.cpp (`core.factory_picks`, registered in tests/core/CMakeLists.txt) covering the pinned picks, equal bytes on a second run in a copy, the READ ME sentences and count refusals (SC-001, SC-004)

## Phase 4: User Story 2 - Earlier picks are kept (P1)

**Independent test**: a second pick moves the first set into `earlier picks/1` and the run's file count only grows (SC-002).

- [ ] T008 [US2] Move existing `0 Play first` contents except `earlier picks` into `earlier picks/K` before writing in src/orchestration/factory_picks.cpp (FR-006)
- [ ] T009 [US2] Extend tests/core/test_factory_picks.cpp with the second pick and the file-count check (SC-002)

## Phase 5: User Story 3 - Only honest, checked songs (P1)

**Independent test**: held, failed, tampered and MIDI-mismatched songs are skipped and listed with their reasons (SC-003).

- [ ] T010 [US3] Implement the MIDI choice (first `.mid` of the latest `midi` step whose bytes match the recorded `after` hash, else skip with `midi`) and the skip list with reasons `record`, `state`, `midi` in src/orchestration/factory_picks.cpp (FR-004)
- [ ] T011 [US3] Refuse `factory.pick_out_repo` for a run path with a `MidiGenesis-out` folder, and `factory.pick_empty` before anything is moved, in src/orchestration/factory_picks.cpp (Edge Cases, Clarifications)
- [ ] T012 [US3] Extend tests/core/test_factory_picks.cpp with the planted skips, the out-repo refusal and the empty refusal (SC-003)

## Phase 6: Polish

- [ ] T013 [P] Add tests/cli/factory_pick.cmake (`cli.factory_pick`, registered in tests/cli/CMakeLists.txt after cli.factory_notes) for the CLI lines and the exit codes
- [ ] T014 [P] Document `factory pick` in docs/cli/README.md after the listening-notes section
- [ ] T015 Build through the token and run `core.factory_picks`, `cli.factory_pick`, `cli.factory_*`, `core.factory_*` and `cli.usage_exit_code`

## Dependencies

T001-T002 first; US1 (T003-T007) before US2 and US3 (both extend the same file and test); Polish last. US2 and US3 touch the same file, so they run in sequence.

## Implementation strategy

MVP is US1. US2 and US3 are small additions to the same unit, delivered in the same branch before the drop-ready message.
