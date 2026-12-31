# Tasks: Cost per attempted and per accepted song of a factory run, with the time it took (MG-4019)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/song-cost.md

**Tests**: asked for by the acceptance text, and written before the code. The targeted run is in quickstart.md.

## Phase 1: Setup

- [ ] T001 Register the program `factory_song_cost_check` and the test `backlog.cap_0052.ac02_show_cost_valid_output` (pass text "factory_song_cost_check: OK", TIMEOUT 300) in tests/privacy_provider.cmake, and `cli.cap_0052_factory_song_cost` in tests/cli/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Hand out the priced attempts (`AttemptCost`: song, number, cost, at worst case, other route) and share `addCost`, `costText` and `costSumJson` in include/midigenesis/orchestration/factory_accepted_cost.h and src/orchestration/factory_accepted_cost.cpp; the text and JSON of `accepted-cost` stay byte-identical

## Phase 3: User Story 1 - what a song costs, honestly divided (P1)

**Independent test**: case `songsAndRun` of `backlog.cap_0052.ac02_show_cost_valid_output`

- [ ] T003 [US1] Case `songsAndRun` in tests/core_standalone/factory_song_cost_check.cpp: 3 songs, 4 attempts on `cli` (0.10 failed, 0.20 replied; 0.40 held; 0.50 replied): total 1.20, per attempted song 0.40, per accepted song 0.60; the total equals `acceptedCosts`; the same with one attempt on `api`: the routes add up; the planted reports "divided by 4 attempts" and "without the cli attempts" differ from the key; no accepted song: none, with the reason; picks; an unknown cost is "at least", the worst case "at most"; a mock run costs 0 and says so; a live runner: "figures so far"; after every report the bytes of the folder are the same
- [ ] T004 [US1] `songCosts(runDir, usePicks, now, live)`, `songCostJson`, `songCostText` in include/midigenesis/orchestration/factory_song_cost.h and src/orchestration/factory_song_cost.cpp: "Songs with at least one attempt, whatever its result" are attempted; routes other than cli, api and mock are `unknown`

## Phase 4: User Story 2 - how long a song takes (P1)

**Independent test**: case `times` of the same program

- [ ] T005 [US2] Case `times` in tests/core_standalone/factory_song_cost_check.cpp: 30, 40, 60 and 50 s give 30/40/60/60 for the attempts, and 50/50/70/70 for the two accepted songs; ten known times give p90 at place 9; no end, an end before the start and a lost folder are missing, never 0; no measured time at all
- [ ] T006 [US2] The times in src/orchestration/factory_song_cost.cpp: "the value at place ceil(p/100 × n) of the sorted times"

## Phase 5: User Story 3 - what became of every planned song (P1)

**Independent test**: case `outcomes` of the same program. Needs MG-2354's additions (its tasks T021 to T024).

- [ ] T007 [US3] Case `outcomes` in tests/core_standalone/factory_song_cost_check.cpp: one song in each of the six groups; a timeout after sending, then an offline retry: refused before sending, with the timeout still listed; a call stopped by Offline while it ran (state `uncertain`, kind `offline`) is possibly charged; `reached_model` false with a timeout is possibly charged; a damaged record is possibly charged; a held reply is named as waiting to be read; a mock run shows "3 of them mock"
- [ ] T008 [US3] `failureKindFromName` in include/midigenesis/ai/provider.h and src/ai/provider/provider.cpp, used by src/workspace/durable_tool_loop.cpp in place of its own list
- [ ] T009 [US3] The mapping of data-model.md ("Attempt to unit outcome") and research.md R2 in src/orchestration/factory_song_cost.cpp, and the outcome part of the text and the JSON

## Phase 6: The command

- [ ] T010 tests/cli/factory_song_cost.cmake: text, `--picks --json`, a mixed folder, a folder without a plan, a missing `--run` and an unknown option (exit 2)
- [ ] T011 Row `song-cost` in src/cli/factory_batch_cli.cpp (help line, allowed options, output, `kBatch`)

## Phase 7: Polish

- [ ] T012 New shown words to the list for the owner (closeout/night-new-texts.md, outside the repository)
- [ ] T013 Build `mg_core_tests` and `midigenesis`, run quickstart.md step 2, and name the log here
- [ ] T014 With the first build: renew the generated lists (tests/resources/generated/reference/, command reference and interface index) in a commit of their own
- [ ] T015 Planted faults of the acceptance (divided by attempts only; local attempts left out) in a build of their own: only with the owner's yes. The test holds both as compared wrong reports already

## Dependencies

T001 and T002 first. T003 before T004, T005 before T006, T007 before T009, T010 before T011. T008 before T009. T013 to T015 last.

## Parallel opportunities

T010 and T008 touch files of their own.

## Implementation strategy

User Stories 1 and 2 are the acceptance of MG-4019 and stand alone. User Story 3 adds the caller that MG-2354 T019 asks for.
