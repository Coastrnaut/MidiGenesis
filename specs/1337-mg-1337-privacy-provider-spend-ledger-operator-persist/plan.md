# Implementation Plan: Per-request cost records of a paid run (MG-1337)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The paid-run driver (tests/tools/real_validation.cpp) builds its provider chain through `ProviderChainOptions`
(real_validation.cpp:3290-3318, src/qt/provider_factory.cpp:340-410): the MG-871 key ring (`KeyRolloverProvider`,
src/ai/keys/key_ring.cpp:754) inside the validation budget (`BudgetedProvider`, src/ai/keys/budget.cpp). Both decide a
worst case and a charge on their own, in floating point: the ring converts `preflightEstimate(...).cost.amount` with
`worstMicros(double)` and `chargedMicros(double)` (key_ring.cpp:43-44) and settles by `keyRingCostWithoutUsage`
(key_ring.cpp:502); the budget charges in `recordResult` (budget.cpp:476-507), where every HTTP >= 400 without usage is
"assumed not billed" and a request without usage is charged a double estimate. No per-request record is written.

This feature adds one core cost record `mg.spend_record/1` (include/midigenesis/ai/spend_record.h,
src/ai/keys/spend_record.cpp) priced in whole micro-USD by MG-1336's core tariff (`spend_tariff.h`,
`classMicros`/`billedMicros`/`uncachedEquivalentMicros`; the driver's double `PriceTable` is turned into that tariff
by `spendTariffFromPrices()`, exact for prices with at most six fraction digits), a JSON-lines writer, a per-task summary and a per-key
reconciliation against `KeyRingLedger`. One shared function pair, `spendWorstCaseMicros()` and `spendCharge()`, replaces
the two private rules: the ring calls them in `KeyRolloverProvider::send`, the budget in `preflight`/`recordResult`.
`BudgetedProvider` gains an optional record sink (`setSpendRecorder`), set by the factory from a new
`ProviderChainOptions::spendRecorder`, which real_validation fills when `--spend-records FILE` is given. Without the
option nothing is written (old route).

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core: `include/midigenesis/ai/budget.h` + `src/ai/keys/budget.cpp`,
`include/midigenesis/ai/key_ring.h` + `src/ai/keys/key_ring.cpp`, `include/midigenesis/ai/spend_tariff.h` (MG-1336),
`midigenesis/core/json.h`, `midigenesis/core/platform.h` (flushed append); Qt layer:
`include/midigenesis/qt/provider_factory.h` + `src/qt/provider_factory.cpp` (one option); driver:
`tests/tools/real_validation.cpp` (one option)
**Storage**: a new JSON-lines record file chosen by the operator (`--spend-records FILE`, `mg.spend_record/1`) and its
end-of-run summary (`FILE.summary.json`, `mg.spend_summary/1`); the
key-ring ledger (`mg.keyring_ledger/1`) and the budget ledger are unchanged
**Testing**: new Qt-free program `spend_record_check` (tests/core_standalone/spend_record_check.cpp, links mg_core; one sub-case argument per row, e.g. `COMMAND mg_core_tests spend_record_check ac01`) registered
in tests/privacy_provider.cmake as `backlog.cap_0051.ac01_usage_per_attempted_task`,
`backlog.cap_0051.ac02_multikey_totals_match_receipts`, `backlog.cap_0051.ac03_integer_micro_usd_round_trip`,
`backlog.cap_0051.ac04_cache_write_read_separate`, `backlog.cap_0051.ac05_ring_validation_one_estimator`,
`backlog.cap_0051.ac06_uncached_reference_invariant`, `backlog.cap_0051.ac07_per_task_denominator`,
`backlog.cap_0051.ac08_reported_label_only_endpoint`; regression: `core.r6_multikey_*` (tests/ai/multikey/multikey.cmake),
`core.budget_estimate_vs_recorded`, the MG-176 budget tests and the `test_real_validation_budget` Qt test unchanged and
passing (the charge-rule change is checked against them; see research R4)
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core, CLI tools and MCP; this is paid-run tooling
**Performance Goals**: one record line per request (well under 1 ms beside a provider call)
**Constraints**: mg_core stays Qt-free and network-free; no floating point in any record amount; tests use mock
providers and planted records only (zero outbound connections); reservation before send, no resend and no silent key or
provider switch unchanged; no prompt, answer, key, e-mail or path in a record
**Scale/Scope**: about 350 lines in spend_record.cpp, about 40 lines changed in budget.cpp and key_ring.cpp, 10 in the
factory, 15 in real_validation; one test program of about 450 lines

## Constitution Check

- I Native toolchains: C++ and CMake only. PASS
- II Offline deterministic core: records are pure functions of answers, tariff and context; integer arithmetic. PASS
- III Safe optional integrations: the recorder never sends; a failed record write blocks the next send (no send without
  its record), never resends. PASS
- V Honest verification: an independent fixed-point answer key in the test; mocks are labelled and never count as a
  real model's records. PASS
- VI No unsupported claims: missing counts stay missing; a local estimate is never labelled reported. PASS
- VII Privacy: labels, counts, codes and amounts only. PASS

Post-design re-check: PASS (no Qt in core, no network, no ledger format change).

## Project Structure

### Documentation (this feature)

```text
specs/1337-mg-1337-privacy-provider-spend-ledger-operator-persist/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md  analysis.md
├── contracts/spend-record.md
└── checklists/requirements.md, checklists/cost-records.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/spend_record.h     # SpendRecord, TokenCount{value, origin}, SpendContext, spendRecordJson/FromJson,
                                          # SpendRecordFile (append + flush), spendByTask(), reconcileKeyRecords(),
                                          # spendWorstCaseMicros(), SpendCharge, spendCharge()
src/ai/keys/spend_record.cpp              # all of the above (globbed into mg_core by src/CMakeLists.txt)
include/midigenesis/ai/budget.h           # BudgetedProvider::setSpendRecorder(SpendRecorder)
src/ai/keys/budget.cpp                    # preflight worst case and recordResult charge via the shared pair; recorder call
src/ai/keys/key_ring.cpp                  # KeyRolloverProvider::send uses spendWorstCaseMicros()/spendCharge(); worstMicros and
                                          # chargedMicros (double) removed; sets the thread-local last used key label
include/midigenesis/ai/key_ring.h         # keyRingLastUsedLabel(): the key label of this thread's last ring send ("" if none)
include/midigenesis/qt/provider_factory.h, src/qt/provider_factory.cpp   # ProviderChainOptions::spendRecorder → budget layer
tests/tools/real_validation.cpp           # --spend-records FILE (opens SpendRecordFile in the run folder, writes FILE.summary.json
                                          # at the end; context: task = role
                                          # task label, lane = share name, key = keyRingLastUsedLabel())
tests/core_standalone/spend_record_check.cpp  # backlog.cap_0051.ac01..ac08 sub-cases, answer key, planted faults
tests/privacy_provider.cmake              # program + eight rows
tests/r6/end_user_paths/honesty-reasons.json   # only if a row uses PASS_REGULAR_EXPRESSION with this new program
tests/resources/generated/reference/interfaces/interface-index.json   # regenerated for `mg.spend_record/1` and the option
tests/governance/gate_core_step/core-step-dropped-tests.tsv   # only if the core filter drops the rows (check at implement)
```

**Structure Decision**: records and the shared rule live in mg_core beside the budget and the key ring; the Qt factory
only passes the sink through; the driver opens the file. No studio, GUI or MCP change.

**Shared with**: `include/midigenesis/ai/spend_tariff.h` / `src/ai/keys/spend_tariff.cpp` are owned by MG-1336 (this
plan reads them and adds no tariff parser). `src/ai/keys/budget.cpp` is shared with MG-1374 (`conservativeInputBound`,
used inside `BudgetedProvider::preflight`): `spendWorstCaseMicros()` takes its input bound from the same function the
preflight uses, so there is still one input estimator, and this plan adds no input bound. `src/ai/keys/key_ring.cpp` and
`key_ring.h` are shared with MG-1377 (`creditExhausted` overload, carry-overs, `sendCarryover`): this plan changes only
the worst case and charge lines of `KeyRolloverProvider::send` and adds `keyRingLastUsedLabel()`; `sendCarryover` should call
the same shared pair. `tests/tools/real_validation.cpp` is shared with MG-1374, MG-1375 and MG-1378 (this plan adds only
`--spend-records`). `tests/privacy_provider.cmake` is the append-only row file of every spend-ledger sibling. MG-1314's
`chargeBasis()` is the workspace ledger's classification (src/workspace/provider_budget.cpp) and is not touched here;
`spendCharge()` is the ai-layer rule of the two decorators.

## Splits

Estimated about 5 h, over the 3 h rule (cycle-time rule 7). Proposed split (new id needed from the lead):

- **MG-1337 (this id)**: AC-1, AC-3, AC-4, AC-6, AC-7, AC-8: the record, the file, the sink, the per-task summary and
  the driver option (tasks T001-T019, T026-T030).
- **Split id (proposed "MG-1337 part 2")**: AC-2 and AC-5: the per-key reconciliation and the one shared worst case and
  charge rule in both decorators (tasks T020-T025). It touches key_ring.cpp beside MG-1377 and should follow it.

No GUI part.

## Complexity Tracking

None.
