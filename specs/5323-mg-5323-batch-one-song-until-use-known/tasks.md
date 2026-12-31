# Tasks: A song batch makes one song at a time until it knows what one song uses

**Input**: Design documents from `/specs/5323-mg-5323-batch-one-song-until-use-known/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/first-song-alone.md, quickstart.md

**Tests**: asked for by the order (tests first, stand-ins only). "Red first" = red on the code before this feature (534660689c). A box is ticked only from a log or an
independent reader's report (tick rule); the writer built and ran nothing.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [x] T001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.factory_first_song_alone no. 668, cli.factory_first_song_alone no. 4429, test_factory_first_song_alone no. 1843 Passed) Register `core.factory_first_song_alone`, `cli.factory_first_song_alone` and `test_factory_first_song_alone` beside MG-4573's and the song factory panel's tests in `tests/CMakeLists.txt`, `tests/cli/CMakeLists.txt` and `tests/qt/CMakeLists.txt`

## Phase 2: Foundational

- [ ] T002 [P] In `tests/core_standalone/factory_usage_estimate_check.cpp` add: `full` counts replied songs and held ones of the class `ok`, not failed, uncertain, declined or cut-off ones; `usageKnown` is true with a planned use or `full` > 0 (red first: doesn't compile)
- [x] T003 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.factory_first_song_alone no. 668, cli.factory_first_song_alone no. 4429, test_factory_first_song_alone no. 1843 Passed) Add `UsageEstimate::full` and `usageKnown` in `include/midigenesis/ai/factory.h` and `src/ai/factory/factory_run.cpp` (data-model: "`full` counts the songs behind `songs` whose record has the class `ok` or the state `replied`")

## Phase 3: User Story 1 - The first song goes alone (P1)

**Goal**: one song until the use is known. **Independent test**: `cli.factory_first_song_alone`.

- [ ] T004 [P] [US1] Write `tests/cli/factory/test_factory_first_song_alone.cpp`: no `--jobs`, 89%, 4 points, then 93%: one attempt folder, exit 4 (red first); `--jobs 8` named: the same (red first); at 10% the songs after the first overlap; planned use 0.5: they overlap from the start; the program ended while the first song is made and started again: cell 1 isn't sent again by itself, cell 2 goes alone (red first)
- [ ] T005 [P] [US1] Write `tests/core_standalone/factory_first_song_alone_check.cpp`, part 1: a held first song and the default number of jobs: one send while it is held (red first); the first song fails, times out, is uncertain, takes no whole second, shows no rise: the second goes alone and the third waits (red first); one full song with a figure: side by side; planned use, a folder with a finished song: side by side at once; STOP during the wait: no second send; a five-hour figure that appears later while songs are under way (red first)
- [x] T006 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.factory_first_song_alone no. 668, cli.factory_first_song_alone no. 4429, test_factory_first_song_alone no. 1843 Passed) Add the rule to `readUsage` in `src/ai/factory/factory_run.cpp`: wait for the own songs, or refuse a booked song
- [x] T007 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.factory_first_song_alone no. 668, cli.factory_first_song_alone no. 4429, test_factory_first_song_alone no. 1843 Passed) Give the existing tests that need two songs at once on a guarded stand-in route a planned use per song (`tests/core_standalone/factory_run_check.cpp`, `factory_drills_check.cpp`, `factory_reset_wait_check.cpp`, `factory_model_alias_check.cpp`, `factory_held_check.cpp`, `tests/cli/factory/*.cpp`, `tests/gui/*.cpp`), without a change of what they check

## Phase 4: User Story 2 - No reading, no song (P1)

**Goal**: no song on an unknown figure. **Independent test**: `core.factory_first_song_alone`, part 2.

- [ ] T008 [US2] Add part 2 to `tests/core_standalone/factory_first_song_alone_check.cpp`: no estimate and a weekly-only shared reading; the full reading throws, gives nothing (red first, both) or is refused: 0 sends, `factory.usage_unknown`; a full reading with the weekly figure only: sent; with "wait for the reset": asked again and sent once a figure comes
- [x] T009 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.factory_first_song_alone no. 668, cli.factory_first_song_alone no. 4429, test_factory_first_song_alone no. 1843 Passed) Pause without a full reading, with or without an estimate, in `readUsage` in `src/ai/factory/factory_run.cpp`

## Phase 5: User Story 3 - The person reads why (P2)

**Goal**: the reason in the command and the studio. **Independent test**: `test_factory_first_song_alone`.

- [ ] T010 [P] [US3] Write `tests/gui/test_factory_first_song_alone.cpp` (offscreen): the Run page shows the line while the first song is made and its usual text after it (red first); a login without a five-hour figure: the line for the first song (T021)
- [ ] T011 [US3] In the core and the command test: the line once per waiting cell, the words for one and for several songs, one `usage_wait_own` event (red first)
- [x] T012 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.factory_first_song_alone no. 668, cli.factory_first_song_alone no. 4429, test_factory_first_song_alone no. 1843 Passed) Say the line by `print` and `onWaiting` once per waiting cell and clear it when the wait is over, in `src/ai/factory/factory_run.cpp`

## Phase 6: After the first outside reading (closeout/reads-5323.md, ruling 531)

- [ ] T018 [US1] Every waiting job looks again after each ended song: test "all-at-once" in `tests/core_standalone/factory_first_song_alone_check.cpp` (red first), then the count of ended songs in `src/ai/factory/factory_run.cpp`
- [ ] T019 [US1] The larger of the planned use and the folder's figure while no full song has one: tests in `tests/core_standalone/factory_usage_estimate_check.cpp` and "failed-beside-planned" (red first), then `usageEstimate`
- [ ] T020 [US2] No shared reading from before the last start after a restart: test "old-shared-figure" (red first), then `readUsage`
- [ ] T021 [US1] The first song alone also without a five-hour figure: tests "no-five-hour-figure", "figure-comes-later" and `tests/gui/test_factory_first_song_alone.cpp` (red first), then `UsageEstimate::fullNoFigure` and `readUsage`
- [ ] T022 [US3] `factory plan` and `factory ask` print the planned use per song, in `src/cli/factory_batch_cli.cpp`; test in `tests/cli/factory/test_factory_first_song_alone.cpp` (red first)
- [ ] T023 [US1] A refused booked song gives its booking back and is sent by the next start: "MG-5323 booked, use unknown" in `tests/core_standalone/factory_held_check.cpp` (red first), then `factory_run.cpp`
- [ ] T024 [US1] A known use and no five-hour figure: one song at a time, each after a new report: tests "known-use-no-figure" (red first) and "known-use-old-typed-figures", then `readUsage`

## Phase 7: Polish

- [ ] T013 [P] Extend `docs.factory_usage_headroom_text` in `tests/docs/promise_texts/promise_texts.cmake` (red first)
- [x] T014 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: docs/cli/README.md:950-965) Change "Song factory: automatic usage readings" in `docs/cli/README.md` (FR-010) and the comments of `include/midigenesis/ai/factory.h`
- [x] T015 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: words-gate-17.md:58-71, approved 12-30 21:08, and reads-5323.md) List the new sentences for the owner's yes (words list of the gate, outside the repository) and put `.specify/feature.json` back
- [x] T016 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; the log: gate 32, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, core.factory_first_song_alone no. 668, cli.factory_first_song_alone no. 4429, test_factory_first_song_alone no. 1843 Passed) Build Release and run the tests of quickstart.md and every test that has "factory" in its name; the log is the source of the ticks
- [x] T017 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: reads-5323.md judged both lists; the owner read the sentences, words-gate-17.md:58-71, approved 12-30 21:08) An independent reader judges `checklists/requirements.md` and `checklists/money.md`; the owner reads the new sentences

## Dependencies & Execution Order

- T001 to T003 first; T003 blocks T006. US1 before US2 and US3 (one function, `readUsage`). T007 in the same step as T006, else existing tests go red.
- T004, T005 and T010 touch different files and can be written side by side; T013 beside any of them.
- T018 to T024 after T012. T016 after T014 and T024; T017 after T016.

## Parallel Example

```text
T004 tests/cli/factory/test_factory_first_song_alone.cpp
T005 tests/core_standalone/factory_first_song_alone_check.cpp
T010 tests/gui/test_factory_first_song_alone.cpp
```

## Implementation Strategy

US1 alone already stops the loss of eight songs; US2 closes the other way to it; US3 explains the wait. All three go in together, because a wait without a word looks like a fault.
