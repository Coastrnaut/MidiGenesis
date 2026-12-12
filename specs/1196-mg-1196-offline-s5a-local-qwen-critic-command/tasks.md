# Tasks: Offline S5a local-Qwen critic command (MG-1196)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/critique-s5a.md](contracts/critique-s5a.md), [quickstart.md](quickstart.md)

Builds and tests run through the build and test tokens. No test contacts a real model; spend 0 USD. Holdout paths are
never read.

## Phase 1: Setup

- [X] T001 Record before evidence in `specs/1196-mg-1196-offline-s5a-local-qwen-critic-command/evidence/runner-before/`: the facts text and S5a user text that the runner's current helpers produce for each dev fixture song, captured by a small offline test harness that calls those helpers on the fixture's measurement output (never by running `real_validation fullsong --dry-run`, which CLAUDE.md forbids as a no-send probe)

- [X] T001a Write `evidence/reference-3190b5597.tsv` (columns `item sha256`): the sha256 of the `kS5aSystem` text at commit `3190b5597` and of each facts-helper output on each committed dev fixture, from a harness built from `3190b5597`'s helper source in an agent slot (never the frozen bin-root, freeze worktree or reserve-build binaries) (FR-011)
- [X] T001b Capture into `evidence/request-before/` the request body bytes `real_validation` builds for an S5a call on one dev fixture, received by a loopback stand-in server or taken from the provider's request serializer; byte check only, never a model result, never `fullsong --dry-run` (FR-012)

## Phase 2: Foundational (one shared source)

- [X] T002 Move `kS5aSystem`, `factsFromS4` and `factsText` from `tests/tools/real_validation.cpp` into `include/midigenesis/orchestration/prompt_kit.h` and `src/orchestration/prompt_kit.cpp` (Qt-free); the runner calls the moved helpers; fact line format `<id><" ! " or three spaces><text>\n`
- [X] T003 Re-capture the runner evidence into `evidence/runner-after/` and require it byte-identical to `runner-before/`; capture `evidence/request-after/` the same way as T001b and require it byte-identical to `request-before/` (FR-012, SC-006)
- [X] T003a Add an orchestration test (registered with the prompt-kit tests) that compares the sha256 of the prompt kit's S5a system text and of the facts output on each dev fixture with `evidence/reference-3190b5597.tsv` copied into the test fixtures (FR-011, SC-005)

## Phase 3: User Story 1 - print the S5a facts (P1)

**Independent test**: printed text equals the runner's facts text for every dev fixture.

- [X] T004 [US1] Add test cases for `critique facts` (fixture byte identity, missing file, repeat identical, no-facts song prints nothing and exits 0) in `tests/cli/studio/critique/critique_check.cpp` and register them in `tests/cli/studio/critique/critique.cmake`
- [X] T005 [US1] Implement `studio critique facts --song <file.mgl> [--seed N]` in `src/cli/studio/studio_critique.cpp`: compile and measure as S3/S4 (seed 1 default), print the shared facts text on stdout only

## Phase 4: User Story 2 - run the S5a critic locally (P1)

**Independent test**: with the loopback stand-in server, the three files are written, system text equals the S5a text, hashes match; non-loopback refused with no connection.

- [X] T006 [US2] Add test cases in `tests/cli/studio/critique/critique_check.cpp` (registered in `critique.cmake`): success with the loopback stand-in; non-loopback host refused before connecting; name resolving to a non-loopback address refused; redirect refused; no consent refused; server down (prompt and `hashes.json` written, reply hash empty, no retry); non-JSON reply (`studio.critique.reply_not_json`); truncated reply (`truncated: true`); no-facts song (`studio.critique.no_facts`); a non-`local:qwen` provider refused; `hashes.json` carries `build`
- [X] T007 [US2] Implement `studio critique s5a --song <file.mgl> --out <folder> [--seed N] [--max-output-tokens N] [--timeout-s N]` in `src/cli/studio/studio_critique.cpp`: order consent, loopback, write `prompt.json` (fields `system`, `user`, `model`, `endpoint`, `max_output_tokens` default 4096, `seed`, `song_sha256`), one request (300 s default, 0 USD cap), write `reply.txt` and `hashes.json` (`prompt.json`, `reply.txt` sha256 or null, `truncated`, `parsed`, `build` with product version and commit, FR-013); refuse every provider other than `local:qwen` with `studio.provider.unavailable_in_cli`; never resend, never switch provider, no remote fallback (FR-014)
- [X] T008 [US2] In `src/cli/studio/studio_core.cpp` allow `local:qwen` only for `critique s5a` (all other commands still refuse with `studio.provider.unavailable_in_cli`) and add exit-code rows for `studio.provider.not_loopback` and `studio.critique.no_facts` (refused) and `studio.critique.reply_not_json` (provider output)

## Phase 5: Polish

- [X] T009 Add the two commands and the three codes to `docs/cli/README.md` and the exit-code catalog, in plain English, with the new-segment rule (a run on a build with MG-1196 is never pooled with frozen-build runs of record) in the README and in `critique s5a --help` (FR-013)
- [x] T010 Build Release; run through the test token `ctest -R "^cli\.studio\.|^orchestration\.|^(governance|docs)\."` and the runner's own tests; all pass; write the quickstart results to `evidence/quickstart.txt`

## Dependencies

T001, T001a and T001b before T002. T003a after T002. T002-T003 before US1 and US2. US1 and US2 are independent after Phase 2 (both edit `studio_critique.cpp`, so not in parallel). T009-T010 last.

## Implementation strategy

MVP: Phase 2 and US1 (the facts printer research needs for path B), then US2.

## Phase 6: Convergence

- [X] T011 Wire a network-capable host for Host::localModel (a decision on the MG-332 allow-list or a separate host linking the Qt network support), with the name-resolution and redirect refusal and a real loopback stand-in server test, so `critique s5a` completes on a released binary per FR-003, FR-004 and US2/AC1 (partial; parked for the lead and owner: security-relevant architecture choice)
  - Done 2026-12-12 under owner decision option A (link studio to network; ADR 0008 amendment). Run at c8ca10d8b: the feature's targeted tests (28 of 28 passed, including `cli.studio_critique_s5a_loopback`). Full governance, docs, CLI and studio suites: run deferred to the final test run.
