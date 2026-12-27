# Tasks: Per-request cost records of a paid run (MG-1337)

**Targeted tests (cycle-time rule 2)**:
`^(backlog\.cap_0051\.ac0[1-8]_.*|test_real_validation_spend_records|core\.uncached_equivalent|core\.r6_multikey.*|core\.budget.*|test_real_validation_budget|governance\.(interface_index|r6_test_honesty))$`
(after the split, part 1 runs `ac0[134678]` and part 2 runs `ac0[25]` with the same regression rows)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md),
[contracts/spend-record.md](contracts/spend-record.md), [quickstart.md](quickstart.md)

**Agent scope**: mock providers and planted records only; zero outbound connections; no paid run, no `claude`, no live
model call. Paid runs and the comparison with the provider's usage page are operator-run and not tasks here.

**Split marker**: tasks marked **[part 2]** (T020-T025) are split out to **MG-4744** and are built there, not here (AC-2 per-key reconciliation, AC-5 one
worst case and charge rule in both decorators); all other tasks are MG-1337 part 1.

**New test names**: `backlog.cap_0051.ac01_usage_per_attempted_task`, `backlog.cap_0051.ac02_multikey_totals_match_receipts`,
`backlog.cap_0051.ac03_integer_micro_usd_round_trip`, `backlog.cap_0051.ac04_cache_write_read_separate`,
`backlog.cap_0051.ac05_ring_validation_one_estimator`, `backlog.cap_0051.ac06_uncached_reference_invariant`,
`backlog.cap_0051.ac07_per_task_denominator`, `backlog.cap_0051.ac08_reported_label_only_endpoint`.
**New interface names**: schemas `mg.spend_record/1`, `mg.spend_summary/1`; driver option `real_validation --spend-records`.

## Phase 1: Setup

- [X] T001 Confirm MG-1336's `include/midigenesis/ai/spend_tariff.h` (`SpendTariff`, `classMicros`, `billedMicros`, `uncachedEquivalentMicros`) is on main; if not, stop and report the dependency (do not add a second tariff)
- [X] T002 Add the test program `spend_record_check` to tests/privacy_provider.cmake (`mg_test_program(mg_core_tests spend_record_check core_standalone/spend_record_check.cpp)`, link mg_core, `mg_apply_flags`), with eight `add_test` rows named as listed above, `COMMAND mg_core_tests spend_record_check acNN`, `PASS_REGULAR_EXPRESSION "spend_record_check acNN: OK"`, `TIMEOUT 300`
- [X] T003 Create tests/core_standalone/spend_record_check.cpp with a sub-case dispatcher (`ac01`..`ac08`), a scripted mock provider (no network), and an independent fixed-point answer key written in the test (its own `ceil(n*r/10^6)`, not calling the library)

## Phase 2: Foundational

- [X] T004 Declare in include/midigenesis/ai/spend_record.h: `TokenOrigin {reported, estimated, missing}`, `TokenCount {std::optional<std::int64_t> value; TokenOrigin origin}` ("absent when `origin` is `missing`; never 0 in place of absent"), `SpendOutcome` (`charged_reported | charged_worst | held_unresolved | released | unpriced | refused_unsent`), `SpendRecord` with every field of data-model.md, `SpendCharge {kind, micros}`, `SpendRecorder` callback type
- [X] T005 Implement `spendTariffFromPrices(const PriceTable&)` in src/ai/keys/spend_record.cpp: each USD-per-MTok price times 10^6 must lie within 10^-6 of a whole number, else refuse with `spend_tariff.not_exact` (FR-016)
- [X] T006 Implement `spendWorstCaseMicros(req, tariff, model)` in src/ai/keys/spend_record.cpp with the preflight's input bound (`estimateInputTokensUpperBound`, or MG-1374's `conservativeInputBound` if merged), `maxTokens` at the output rate, and for `cachePrefix` the whole input at the dearer of input and cache-write 5m rate with the cache-read rate required (contract "Amounts"); unknown when a needed rate is missing
- [X] T007 Implement `spendCharge(response, worst, tariff, model)` in src/ai/keys/spend_record.cpp per the contract charge table (MG-871 amendment 001 table, with `response.truncated` charged at the worst case, never held or released)
- [X] T008 Implement `makeSpendRecord`, `spendRecordJson` and `spendRecordFromJson` in src/ai/keys/spend_record.cpp: counts from `TokenUsage` labelled `reported` only when `usage.reported`; `cache_write_5m = cacheCreationInputTokens - cacheCreation1hInputTokens`; `reasoning` only with the MG-1293 breakdown flag, else `missing`; `billed_micros` only when every count is `reported` and every rate known; checked 64-bit sums (`spend_record.overflow`), negative counts refused (`spend_record.negative_count`); a mock record has every amount 0; reader refuses unknown schema, duplicate `request`, missing `opening` line or unknown value with the line number (`spend_record.parse`)
- [X] T009 Implement `SpendRecordFile::open(path, opening)` (refuses an existing file `spend_records.exists`; writes and flushes the `opening` line), `append(record)` (one line, flushed; returns an error on failure) and `readSpendRecords(path)` in src/ai/keys/spend_record.cpp using `midigenesis/core/platform.h` for the flushed append
- [X] T010 Add `keyRingLastUsedLabel()` to include/midigenesis/ai/key_ring.h and set the thread-local label in `KeyRolloverProvider::send` right after `session_.preflight(worst)` succeeds in src/ai/keys/key_ring.cpp (no other change to send in part 1)

## Phase 3: User Story 1 - one exact cost record per request (P1)

**Independent test**: `ac03`, `ac04`, `ac06`, `ac08` pass with mock answers and planted records.

- [X] T011 [US1] Add `BudgetedProvider::setSpendRecorder(SpendRecorder)` to include/midigenesis/ai/budget.h and call it at the end of `BudgetedProvider::recordResult` in src/ai/keys/budget.cpp with request, model, retry index, response, `sent` flag and the worst case from `spendWorstCaseMicros`; a recorder error marks the budget so the next `send` is refused with `spend_records.write_failed` (nothing sent)
- [X] T012 [US1] Add `ProviderChainOptions::spendRecorder` to include/midigenesis/qt/provider_factory.h and pass it to the budget layer next to `setAccountLabel` in src/qt/provider_factory.cpp (around line 402)
- [ ] T013 [US1] Write sub-case `ac03` in tests/core_standalone/spend_record_check.cpp: usage exactly on and one token past a micro-USD boundary, a 0 and an absent cache-write count; amounts equal the answer key after a write/read round trip; plants: a double-rounding pricer and an absent-as-0 reader are both caught
- [ ] T014 [US1] Write sub-case `ac04`: one cache write and one cache read at the same base price give separate billed, booked, uncached-equivalent and write count; plant: read count substituted for write count is caught
- [ ] T015 [US1] Write sub-case `ac06`: a fresh and a cached request with the same counts give the same uncached-equivalent; plant: a reference that applies the cache discount is caught
- [ ] T016 [US1] Write sub-case `ac08`: replay records with missing, endpoint-reported and locally estimated fields; only endpoint values carry `reported`; plant: an estimate labelled `reported` is caught

## Phase 4: User Story 2 - usage per attempted task (P1)

**Independent test**: `ac01`, `ac07` pass.

- [X] T017 [US2] Implement `spendByTask(records)` in src/ai/keys/spend_record.cpp per data-model TaskSummary (every task with a record counts as attempted, refused included; per-task figures as `{total, denominator, quotient_half_up}`)
- [ ] T018 [US2] Write sub-case `ac01`: three tasks with 1, 2 and 4 mock calls, one refused; all three listed with call counts; plant: a summariser that drops failed tasks is caught and the missing task named
- [X] T019 [US2] Write sub-case `ac07`: fixed usage over 3 and over 4 attempted tasks gives total/3 and total/4 with the denominator printed; plant: a fixed denominator is caught

## Phase 5: User Story 3 - key totals agree with receipts (P2) [part 2]

**Independent test**: `ac02` passes.

- [ ] T020 [US3] [part 2] Implement `reconcileKeyRecords(records, const KeyRingLedger&)` in src/ai/keys/spend_record.cpp per data-model KeyReconciliation (from the `opening` amounts, no tolerance, rollovers counted per key)
- [ ] T021 [US3] [part 2] Write sub-case `ac02`: planted two-key ring ledger, a rollover and an unresolved request on key 2; match; plant: a second-key undercount is named with key and amount

## Phase 6: User Story 4 - one worst case and one charge rule (P2) [part 2]

**Independent test**: `ac05` passes; MG-871 and MG-176 regression rows pass.

- [ ] T022 [US4] [part 2] In src/ai/keys/key_ring.cpp `KeyRolloverProvider::send`, replace `worstMicros(pre.cost.amount)` and `chargedMicros(c.amount)` with `spendWorstCaseMicros` and `spendCharge` on the tariff from `spendTariffFromPrices(prices_)`; remove the two double helpers (key_ring.cpp:43-44); keep exactly one inner call, the hard stop, the preflight and `creditExhausted` unchanged; coordinate with MG-1377's `sendCarryover` (it calls the same pair)
- [ ] T023 [US4] [part 2] In src/ai/keys/budget.cpp, take the preflight worst case from `spendWorstCaseMicros` and replace the charge branches of `recordResult` (lines 489-505) with `spendCharge`, keeping the `AttemptRecord` shape and writing the outcome name into `cost.reason`; no booking becomes lower (FR-017)
- [ ] T024 [US4] [part 2] Write sub-case `ac05`: identical roles, limits, a truncated mock answer (`response.truncated`), known and unknown usage through a ring-only chain and a budget-only chain; both bookings equal the independent formula; plant: both wired to one wrong estimator are caught by the formula
- [ ] T025 [US4] [part 2] Re-run `core.r6_multikey*`, `core.budget*` and `test_real_validation_budget`; where an expectation encoded the old 0 booking for an HTTP >= 400 failure after sending, change it in the same commit with the reason "stricter shared charge rule (MG-1337 part 2)"; never loosen one

## Phase 7: Polish and driver (part 1)

- [X] T026 Add `--spend-records FILE` to tests/tools/real_validation.cpp: refuse a path outside `--out` (`spend_records.path_outside_run`) or an existing file before the first send; write the `opening` line from the ring ledger (`keys[]` spent and reserved); fill the recorder context (task = current cell label + `/` + role, lane = share name, key = `keyRingLastUsedLabel()`); at run end or stop write `FILE.summary.json` (`mg.spend_summary/1`, with `reconcileKeyRecords` once part 2 is in)
- [ ] T027 Regenerate tests/resources/generated/reference/interfaces/interface-index.json for `mg.spend_record/1`, `mg.spend_summary/1` and `--spend-records`; add tests/r6/end_user_paths/honesty-reasons.json rows only if `governance.r6_test_honesty` asks for them; check tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the core filter drops the new rows
- [X] T028 Confirm the privacy rule in tests/core_standalone/spend_record_check.cpp: a record written from a mock answer whose text and failure message contain a planted secret-like string holds none of it (labels, counts, codes, hashes, amounts only)
- [X] T029 Build `spend_record_check mg_core_tests real_validation` and run the targeted regex above through the build and test tokens; report per sub-case

- [X] T030 Add tests/qt/test_real_validation_spend_records.cpp (mock adapter only, offscreen, no network) and link it in tests/qt/CMakeLists.txt beside test_real_validation_budget (`target_link_libraries(test_real_validation_spend_records PRIVATE mg_real_validation)`, `TIMEOUT 600`): a path outside `--out` and an existing file are refused before any send; the `opening` line is written first; a mock run writes one record per request and `FILE.summary.json`; a run without `--spend-records` writes no record file

## Dependencies

- T001 before everything; T002-T003 before the sub-case tasks; T004-T009 before US1-US4; T010 before T026.
- US1 (T011-T016) and US2 (T017-T019) are independent of each other after Phase 2.
- Part 2 (T020-T025) follows part 1 and MG-1377's key-ring changes; T026's summary gains the key part once T020 lands.

## Parallel examples

- T013, T014, T015, T016 are sub-cases in one file: write them in sequence, but they can be drafted beside T017.
- T005, T006, T007 are separate functions in one file: one author, in order.

## Implementation strategy

MVP: Phase 1-2 plus US1 (records with exact amounts and honest labels). Then US2 and the driver (T026). Part 2 (per-key
reconciliation and the shared rule in both decorators) is a separate id, merged after MG-1377.

## Phase 8: Convergence

- [ ] T031 Record a request that the key ring refuses before sending as `refused_unsent` with a cost of 0 (`failedBeforeSending` in src/ai/keys/budget.cpp), with a test that sends ring refusals through the recorder, per FR-015 (contradicts)
- [ ] T032 Number the requests per record file, so that a run with two lanes writes no id twice (src/ai/keys/spend_record.cpp), with a test of two chains on one file and of the `production` command, per FR-010 (partial)
- [ ] T033 Refuse `--spend-records` with `--backend cli` before anything is sent, with its own code (`spend_records.cli_backend`, tests/tools/real_validation.cpp), per FR-014 (partial)
- [ ] T034 Run the planted failures of AC-1, AC-3 (missing read as zero), AC-4, AC-6 and AC-8 and name their red logs, per SC-002 (partial)
- [ ] T035 Refuse to send when a price cannot be turned into the exact tariff while records are written (`spend_tariff.not_exact`), per FR-016 (partial)
