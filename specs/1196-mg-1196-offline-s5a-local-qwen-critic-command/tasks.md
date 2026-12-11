# Tasks: Offline S5a local-Qwen critic command (MG-1196)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/critique-s5a.md](contracts/critique-s5a.md), [quickstart.md](quickstart.md)

Builds and tests run through the build and test tokens. No test contacts a real model; spend 0 USD. Holdout paths are
never read.

## Phase 1: Setup

- [ ] T001 Record before evidence in `specs/1196-mg-1196-offline-s5a-local-qwen-critic-command/evidence/runner-before/`: the facts text and S5a user text that the runner's current helpers produce for each dev fixture song, captured by a small offline test harness that calls those helpers on the fixture's measurement output (never by running `real_validation fullsong --dry-run`, which CLAUDE.md forbids as a no-send probe)

## Phase 2: Foundational (one shared source)

- [ ] T002 Move `kS5aSystem`, `factsFromS4` and `factsText` from `tests/tools/real_validation.cpp` into `include/midigenesis/orchestration/prompt_kit.h` and `src/orchestration/prompt_kit.cpp` (Qt-free); the runner calls the moved helpers; fact line format `<id><" ! " or three spaces><text>\n`
- [ ] T003 Re-capture the runner evidence into `evidence/runner-after/` and require it byte-identical to `runner-before/`

## Phase 3: User Story 1 - print the S5a facts (P1)

**Independent test**: printed text equals the runner's facts text for every dev fixture.

- [ ] T004 [US1] Add test cases for `critique facts` (fixture byte identity, missing file, repeat identical, no-facts song prints nothing and exits 0) in `tests/cli/studio/critique/critique_check.cpp` and register them in `tests/cli/studio/critique/critique.cmake`
- [ ] T005 [US1] Implement `studio critique facts --song <file.mgl> [--seed N]` in `src/cli/studio/studio_critique.cpp`: compile and measure as S3/S4 (seed 1 default), print the shared facts text on stdout only

## Phase 4: User Story 2 - run the S5a critic locally (P1)

**Independent test**: with the loopback stand-in server, the three files are written, system text equals the S5a text, hashes match; non-loopback refused with no connection.

- [ ] T006 [US2] Add test cases in `tests/cli/studio/critique/critique_check.cpp` (registered in `critique.cmake`): success with the loopback stand-in; non-loopback host refused before connecting; name resolving to a non-loopback address refused; redirect refused; no consent refused; server down (prompt and `hashes.json` written, reply hash empty, no retry); non-JSON reply (`studio.critique.reply_not_json`); truncated reply (`truncated: true`); no-facts song (`studio.critique.no_facts`)
- [ ] T007 [US2] Implement `studio critique s5a --song <file.mgl> --out <folder> [--seed N] [--max-output-tokens N] [--timeout-s N]` in `src/cli/studio/studio_critique.cpp`: order consent, loopback, write `prompt.json` (fields `system`, `user`, `model`, `endpoint`, `max_output_tokens` default 4096, `seed`, `song_sha256`), one request (300 s default, 0 USD cap), write `reply.txt` and `hashes.json` (`prompt.json`, `reply.txt` sha256 or null, `truncated`, `parsed`); never resend, never switch provider
- [ ] T008 [US2] In `src/cli/studio/studio_core.cpp` allow `local:qwen` only for `critique s5a` (all other commands still refuse with `studio.provider.unavailable_in_cli`) and add exit-code rows for `studio.provider.not_loopback` and `studio.critique.no_facts` (refused) and `studio.critique.reply_not_json` (provider output)

## Phase 5: Polish

- [ ] T009 Add the two commands and the three codes to `docs/cli/README.md` and the exit-code catalog, in plain English
- [ ] T010 Build Release; run through the test token `ctest -R "^cli\.studio\.|^orchestration\.|^(governance|docs)\."` and the runner's own tests; all pass; write the quickstart results to `evidence/quickstart.txt`

## Dependencies

T001 before T002. T002-T003 before US1 and US2. US1 and US2 are independent after Phase 2 (both edit `studio_critique.cpp`, so not in parallel). T009-T010 last.

## Implementation strategy

MVP: Phase 2 and US1 (the facts printer research needs for path B), then US2.
