# Tasks: Per-song reported tokens and dry-run bounds against mock usage (MG-1378)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/song-usage.md, contracts/dry-compare.md

**Test regex (targeted run)**: `^(backlog\.cap_0092\.|core\.factory_run|test_real_validation_(budget|plan_limit)$|governance\.(interface_index|r6_test_honesty)$)`

New test names: `backlog.cap_0092.ac01_per_song_reported_tokens_tagged` (Qt-free),
`backlog.cap_0092.ac02_dry_bounds_vs_mock_usage` (Qt). New CLI rows: `factory song-usage`, `mg_real_run dry-compare`.

## Phase 1: Setup

- [ ] T001 Write RESUME.md (stage, open tasks) in specs/1378-mg-1378-privacy-provider-spend-ledger-system-present/RESUME.md
  Waived by amendments/001.md (2026-12-31). Box open: a reader confirms it.

## Phase 2: Foundational

- [X] T002 Write `usage.reasoning_tokens` (whole number >= 0) into each attempt record only when `resp.usage.reported && resp.usage.reasoningReported`; no other record field changes, in src/ai/factory/factory_run.cpp (usage block near line 773)

## Phase 3: User Story 1 - per-song token totals with every value's origin (P1)

**Independent test**: `backlog.cap_0092.ac01_per_song_reported_tokens_tagged`

- [X] T003 [US1] Declare `struct SongTokenUsage` (fields of data-model.md: cell, title, attempts, reported, missing, input/output/reasoning `{sum, attempts, origin "reported"}` or empty, reasoning_missing, mean_per_reported_attempt `{input_tokens, output_tokens, denominator}` (integer division rounded down) or empty, complete, unreadable), `Result<std::vector<SongTokenUsage>> songTokenUsage(const std::filesystem::path& runDir)` (error `factory.run`) and `Json songTokenUsageJson(const std::vector<SongTokenUsage>&, const std::string& runName)` (schema `mg.factory.song_usage/1`) in include/midigenesis/ai/factory.h
- [X] T004 [US1] Implement them in new src/ai/factory/factory_song_usage.cpp: every planned cell in cell order; `usage.reported == false`, no usage block or an unreadable record makes every field of that attempt missing; a reported field that is not a whole number >= 0 is missing for that field; reasoning only from `usage.reasoning_tokens` of a reported attempt, never derived; `complete` only when `missing == 0`; read-only; add the file to the mg_core source list if src/ai/factory sources are listed explicitly (check the top-level CMakeLists.txt)
- [X] T005 [US1] Add the read-only `factory song-usage --run DIR [--json]` (text line per cell as contracts/song-usage.md; exit 0, 2 usage, 3 `factory.run`/I/O) to the batch command set `kBatch` and the usage text in src/cli/factory_batch_cli.cpp
- [X] T006 [US1] Write tests/core_standalone/factory_song_usage_check.cpp: planted run folder with two songs (song 1: (100,50), (200,80), one unreported (0,0); song 2: one reported with `reasoning_tokens` 40, one reported without), a planted record with `reasoning_tokens` but `reported: false`, an unreadable record, a cell with no attempt, an old-format run (no reasoning fields); expected values computed in the test; asserts the run folder bytes are unchanged after the report; also drives `runFactory` with a planted `Route`/`RouteSender` double (include/midigenesis/ai/factory.h:129-144, no network) whose two answers carry reported usage with and without `reasoningReported`, and asserts `usage.reasoning_tokens` is written only in the first record (FR-001); prints `factory_song_usage_check: OK`
- [X] T007 [US1] Register program `factory_song_usage_check` (mg_core_tests, links mg_core, `mg_apply_flags`) and test `backlog.cap_0092.ac01_per_song_reported_tokens_tagged` (`PASS_REGULAR_EXPRESSION "factory_song_usage_check: OK"`, `TIMEOUT 300`) in tests/privacy_provider.cmake

## Phase 4: User Story 2 - dry-run bounds and the mock comparison (P1)

**Independent test**: `backlog.cap_0092.ac02_dry_bounds_vs_mock_usage`

- [X] T008 [US2] Add `dryRequestBounds(firstInput, requests, maxTokens, price)` (per request number n: input `F + n*(M + kDryTurnReturnTokens)`, output `M`, `reservation_micros` in whole micro-USD rounded up; stage totals; null reservation with `reservation_reason` when no price) and the additive `bounds` block (`money_label: "reservation"`) on the plan and role cells of the aisong dry run, existing fields unchanged, in tests/tools/real_validation.cpp (near lines 2087-2100 and 7188-7256)
- [X] T009 [US2] Add `cmdDryCompare` and the strict row `{"dry-compare", {"dry", "run", "out"}}` (no authorization, share, key, chain or provider) in tests/tools/real_validation.cpp (option rows near line 9686, dispatch near line 9756): read `<dry>/dry-run.json`, `<run>/result.json`, `<run>/wire.jsonl` result events (role label, reported usage); refuse `real.compare_mismatch` (command, brief_hash, seed, provider, model, max_tokens, plan_max_tokens, max_calls) and `real.compare_not_mock` with exit 7 and nothing written; write `mg.real.dry_compare/1` with marks within (both at most the request-number bound) / over (either above, or beyond the call count) / missing; never read or write `charged`; money `{reservation_micros, mock_micros: 0, money_source: "mock"}`; folder names only, never full paths
- [X] T010 [US2] Write tests/qt/test_real_validation_dry_compare.cpp: mock aisong dry run on a planted brief with a planted price, plan limit, role limit and call count; the test's own integer formula for every bound (no product estimate or price function); a mock aisong run of the same brief; the comparison lists every role request once with the expected marks; a planted unreported request is `missing`; a run with another seed is refused `real.compare_mismatch`; a planted non-mock result is refused `real.compare_not_mock`; the output has none of the keys `charged`, `charged_usd`, `spent`, `billed`, `cost_usd`; dry-run send counters stay 0
- [X] T011 [US2] Register `test_real_validation_dry_compare` (links `mg_real_validation`, `TIMEOUT 600`, Qt offscreen environment as its neighbours) as `add_test(NAME backlog.cap_0092.ac02_dry_bounds_vs_mock_usage COMMAND test_real_validation_dry_compare)` in tests/qt/CMakeLists.txt (beside test_real_validation_plan_limit, line ~387)

## Phase 5: Polish

- [X] T012 Regenerate tests/resources/generated/reference/interfaces/interface-index.json if the index lists factory or mg_real_run command rows, then run it with -DMODE=check (0 defects)
- [X] T013 Add the two new tests to tests/r6/end_user_paths/honesty-reasons.json only if they use a new driver with PASS_REGULAR_EXPRESSION, and rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the core filter drops them
- [x] T014 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 6263, 1680, 3966, 1555, 666, 1552, 1557 Passed; note: the record is that report, there is no RESUME.md) Run the targeted regex through the test token, record the results in RESUME.md, then remove specs/1378-mg-1378-privacy-provider-spend-ledger-system-present/RESUME.md before hand-back

## Dependencies

T002 -> T004; T003 -> T004 -> T005 -> T006 -> T007; T008 -> T009 -> T010 -> T011; T007, T011 -> T012 -> T013 -> T014.
US1 and US2 are independent (different files).

## Parallel examples

- [P] US1 (src/ai/factory, src/cli/factory_batch_cli.cpp, tests/core_standalone) and US2 (tests/tools/real_validation.cpp,
  tests/qt) can be built side by side by two agents; they share no file except tests/privacy_provider.cmake (US1 only).

## Implementation strategy

MVP is US1 (the per-song report, Qt-free); US2 follows in the Qt paid-run driver.

## Phase 6: Convergence

- [x] T015 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: src/ai/factory/factory_run.cpp:2852, factory_song_usage_check.cpp:213-216; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 6263 Passed) Leave out `usage.reasoning_tokens` when the provider reports a negative number (src/ai/factory/factory_run.cpp), with a test, per FR-001 (partial)
- [x] T016 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: localDryRunNamesNoCharge in test_real_validation_dry_compare.cpp; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 1555 Passed) Remove "charged", "charges" and "spend" from the dry run's cost texts (tests/tools/real_validation.cpp) and test a local dry run, per FR-010 (partial)
- [x] T017 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: tests/tools/real_validation.cpp:5339-5343 and 5394, unreadableWireLineRefused; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 1555 Passed) Refuse a wire log with an unreadable line (`real.compare_read`), so that no later request number moves, per FR-008 (partial)
- [x] T018 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: tests/tools/real_validation.cpp:5339-5343 and 5394, unreportedRequestIsMissing; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 1555 Passed) Do not mark a stage `within: true` when some of its requests have no usage: `within` is then "missing", per FR-008 (partial)
- [x] T019 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: overRequestIsOver, requestBeyondTheCountIsOver, the three refusal codes, no price in the local dry run; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 1555 Passed) Test an "over" request, a request beyond the call count, an unknown price and the refusal codes by name, per FR-007 to FR-009 (partial)
