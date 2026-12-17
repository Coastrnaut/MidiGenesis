# Tasks: Song factory post-step (MG-3657)

**Input**: Design documents from `specs/3657-mg-3657-factory-post/` (plan.md, spec.md, research.md, data-model.md,
contracts/factory-cli.md, quickstart.md). Tests are required by the spec (AC-4, SC-002).

## Phase 1: Setup

- [ ] T001 Add `cli/factory_post_cli.cpp` to the `midigenesis` executable sources in src/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Declare SongView, JudgeProfile, GuardResult, ReadbackResult, Judgement, Fingerprint, LikenessMatch and the functions `profileFor`, `songViewFromChart`, `judgeSong`, `fingerprintOf`, `riffLikeness`, `hookLikeness`, `compareCatalogue`, `fingerprintJson`/`fingerprintFromJson` in include/midigenesis/analysis/factory_judge.h (Qt-free)

## Phase 3: User Story 2 - judge guards (P1)

Goal: every judge check as a named guard or read-back metric. Independent test: `analysis.factory_judge_*`.

- [ ] T003 [US2] Implement the guards of FR-006 (codes `factory.judge.*`, thresholds per research R3) and the read-back metrics of FR-007 (`readback.*`, never hold) in src/analysis/factory_judge.cpp
- [ ] T004 [US2] Implement `songViewFromChart` (lane code → notes from `chart::toComposition`, bar starts from the time map, sections from the score, comment lines, swing) in src/analysis/factory_judge.cpp
- [ ] T005 [US2] Write tests/analysis/factory_judge_check.cpp with one planted fail and one planted pass per guard and read-back metric (synthetic SongView), registered as `analysis.factory_judge_guards` and `analysis.factory_judge_readback` in tests/analysis/CMakeLists.txt

## Phase 4: User Story 3 - likeness (P2)

- [ ] T006 [US3] Implement `fingerprintOf`, `riffLikeness`, `hookLikeness`, `compareCatalogue` (thresholds riff 0.85, hook 8, same number skipped) in src/analysis/factory_judge.cpp
- [ ] T007 [US3] Add the likeness case `analysis.factory_judge_likeness` (equal riff rotated and transposed → 1.0; hook run of 8 → held; different → pass) in tests/analysis/factory_judge_check.cpp

## Phase 5: User Story 1 and 5 - post-step, attempts and events (P1)

- [ ] T008 [US1] Declare PostOptions, PostResult, EventInput, SongCheck and `postReply`, `appendEvent`, `readEvents`, `songState`, `checkSong` in include/midigenesis/orchestration/factory_post.h
- [ ] T009 [US1] Implement chart extraction (BEGIN/END CHART), chart check, compile (MIDI bytes as midi-export), attempt folder created exclusively (`factory.attempt_exists`), write-once files, `post.json` (`mg.factory.post/1`) and `fingerprint.json` in src/orchestration/factory_post.cpp
- [ ] T010 [US4] Implement accept and coverage reading (`mg.binding/1` chart_sha256, midi_sha256, verdict; coverage receipt sha256 and summary; codes `factory.accept.missing|mismatch|not_strict`) in src/orchestration/factory_post.cpp
- [ ] T011 [US5] Implement the hash-chained `events.jsonl` (`mg.factory.event/1`, UTC and EST times, `prev_sha256`), `songState` (overrides per attempt, `ready|held|delivered`) and `checkSong` (`factory.record_mismatch`, `factory.event_chain_broken`) in src/orchestration/factory_post.cpp
- [ ] T012 [US1] Implement `midigenesis factory post|event|check` (options per contracts/factory-cli.md, exit 0/2/3/5) in src/cli/factory_post_cli.cpp and the dispatch and usage lines in src/cli/main.cpp
- [ ] T013 [US1] Write tests/cli/factory_post.cmake (MIDI equals midi-export; planted chart error held with its line; no-chart reply; near-duplicate catalogue held naming its number; scratch accept not_applicable; binding missing, mismatch, not strict, strict pass with a receipt; attempt 2 repair kept apart; override event makes ready; hand edit refused; broken chain refused) and register `cli.factory_post` in tests/cli/CMakeLists.txt

## Phase 5b: Lead message 15:5x (Music F-1..F-10, safety review A3/AC-5)

- [ ] T016 [US5] Record `inputs`/`outputs` hashes, `--pin NAME=FILE`, `first_pass`, `credit: none` and the judge constants sha256 in `post.json`; holdout guard on every path (`factory.holdout_path`) in src/orchestration/factory_post.cpp and src/cli/factory_post_cli.cpp
- [ ] T017 [US5] Hold repair/hand attempts without `--owner-order` (`factory.repair.no_owner_order`, never overridable); require `--owner-order` on repair events and `--from-version/--to-version` on rebuild events in src/orchestration/factory_post.cpp
- [ ] T018 [US5] Cover T016-T017 in tests/cli/factory_post.cmake (repair without order held, with order ready; pin hash recorded; changed input file refused by the checker)

- [ ] T019 [US3] Cap a riff likeness exemption at 0.90 (FR-018) in src/orchestration/factory_post.cpp; cover the cap in tests/cli/factory_post.cmake

## Phase 6: Polish

- [ ] T014 [P] Document the command family in docs/cli/README.md
- [ ] T015 Build Release, run `^analysis\.factory_judge|^cli\.factory_post$|^cli\.chart|^mcp\.chart_cli_parity$` and record the results

## Dependencies

T001-T002 first; T003-T007 (judge) before T009; T008 before T009-T012; T012 before T013; T014 any time.

## Implementation strategy

MVP = T001-T005 and T008-T013 without likeness (US1, US2, US5); then US3 and US4 in the same branch before the drop.
