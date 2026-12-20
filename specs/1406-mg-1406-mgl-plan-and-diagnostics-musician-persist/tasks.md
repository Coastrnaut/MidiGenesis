# Tasks: Best-of-N plan attempts in `studio song create` (MG-1406)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/song-create-attempts.md
**Tests**: required by the ledger acceptance (`cli.studio_song.best_of_n_plan`).

## Phase 1: Setup

- [x] T001 Add the `attempts` parameter (integer 1..8) and the `attempts` output entry to the create schemas in src/cli/studio/studio_song.cpp

## Phase 2: Foundational

- [x] T002 Create src/cli/studio/studio_song_attempts.h and .cpp: `struct Attempt {seed, failed, reason, score, coverage}`, `int bestAttempt(const std::vector<Attempt>&)` (highest score among non-failed; exactly equal scores: lowest seed; -1 when all failed) and `Json attemptsJson(...)` (requested, kept_seed, profile, profile_note, list in seed order with outcome kept | scored | failed)
- [x] T003 Refuse before anything is saved in cmdSongCreate: `--attempts` outside 1..8, or above 1 with `--until` brief, plan or review → exit 2 `studio.usage.attempts` (src/cli/studio/studio_song.cpp)

## Phase 3: User Story 1 - keep the best attempt (P1)

**Independent test**: a 4-attempt run reports 4 attempts, keeps the highest score (lowest seed on ties), and the draft head equals the kept attempt made alone.

- [x] T004 [US1] At generate with N above 1: for seeds seed..seed+N-1 load the generation plan with `orch::wb::loadPlan(text, seed, &bridge.score())`; failed when it refuses ("compile refused: <first error>"), has no notes ("no notes"), the profile cannot be resolved ("profile unavailable: <message>") or coverage is 0 ("no scorable metric"); else score with `analysis::compositeScore(analysis::computeMetrics(c), profile)`, the profile from `chooseCompositeProfile(c, nullopt)` and `weightProfileFor` (src/cli/studio/studio_song.cpp)
- [x] T005 [US1] Commit only the kept seed through `ws::compilePlan` (req.seed = kept seed); when all fail exit `studio.song.attempts_failed` with error result `{draft, attempts}` and commit nothing (src/cli/studio/studio_song.cpp)
- [x] T006 [US1] Write tests/cli/studio/song/best_of_n_check.cpp: planted `bestAttempt` cases (last-best not chosen by position, exact tie → lowest seed, failed never kept, all failed → -1); a CLI run with `--attempts 4` whose scores are recomputed independently; the draft head's notes equal the kept seed's song; every attempt listed; refusals of T003 with nothing saved
- [x] T007 [US1] Register `cli.studio_song.best_of_n_plan` (mg_core_tests studio_song_best_of_n_check) in tests/core/CMakeLists.txt

## Phase 4: User Story 2 - kept with the song (P2)

- [x] T008 [US2] Store `attempts` in the flow record at generate and report it from the record on later calls of the flow and in `song status` (src/cli/studio/studio_song.cpp); extend the check with a `--resume --until approve --approve` call that reports the same block

## Phase 5: Polish

- [x] T009 Document `--attempts N` and the `attempts` block in the `studio song create` entry of docs/cli/README.md
- [x] T010 Leave the CLI command catalog and reference to the lead's post-merge regeneration (cmake/regen_generated.cmake; agents do not regenerate them on group branches, lead decision 2026-12-07) and run `cli.studio_song.best_of_n_plan` plus the song CLI tests through the test token

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006/T007 → T008 → T009 → T010.

## Parallel opportunities

T009 (docs) beside T006-T008.

## Implementation strategy

MVP is US1 (T001-T007); US2 adds persistence; then docs, generated files and the test run.
