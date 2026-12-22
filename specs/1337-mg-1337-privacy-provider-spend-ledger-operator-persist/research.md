# Research: Per-request cost records (MG-1337)

## R1 Where the record is made

- **Decision**: in `BudgetedProvider::recordResult` (src/ai/keys/budget.cpp:476), through an optional
  `SpendRecorder` callback, because that is the one place that already sees the request, the model, the attempt number,
  the response, the usage and the charge for every attempt, including refused and failed ones.
- **Rationale**: the budget wraps the key ring in the factory chain (src/qt/provider_factory.cpp:367 ring, :395 budget),
  so one hook covers every paid request of the driver; nothing new is added to the send path.
- **Alternatives**: a separate decorator (one more layer, and it would have to re-derive the charge); the driver loop
  (misses retries inside the chain).

## R2 Integer amounts

- **Decision**: all record amounts come from MG-1336's core tariff (`include/midigenesis/ai/spend_tariff.h`,
  micro-USD per million tokens, each class rounded up once). The driver's `PriceTable` (double USD per MTok) is turned
  into that tariff by `spendTariffFromPrices()`: each price times 10^6 must lie within 10^-6 of a whole number (prices
  have at most six fraction digits) or the conversion refuses and the request is unreservable, as an unknown price is
  today.
- **Rationale**: the key ring converts doubles with `worstMicros` (ceil) and `chargedMicros` (llround)
  (key_ring.cpp:43-44), so the ring and a fixed-point bill can differ by one micro-USD per request; AC-3 plants exactly
  that.
- **Alternatives**: a second tariff file next to `--spend-records` (two price sources); keeping doubles and rounding at
  the end (the planted failure).

## R3 One worst case

- **Decision**: `spendWorstCaseMicros(req, tariff, model)` computes in integers the same terms as `preflightEstimate`
  (budget.cpp:95-113): the input bound of the preflight (today `estimateInputTokensUpperBound`, MG-1374's
  `conservativeInputBound` once it lands; this feature does not add an input bound) at the input rate, `maxTokens` at the
  output rate, and for a `cachePrefix` request the whole input at the dearer of the input and the cache-write rate
  (MG-1330); a missing rate gives "unknown", never a lower figure. Both decorators call it.
- **Rationale**: R-IDEA-10949 names two estimators; today the ring uses `preflightEstimate` and the budget uses
  `estimateCost(worst)` or `preflightEstimate` by case (budget.cpp:503). One function removes the drift.

## R4 One charge rule

- **Decision**: `spendCharge(response, worst, tariff, model)` returns one of `charged_reported` (usage reported and
  priced), `charged_worst` (answered without usage, truncated answers included), `held_unresolved` (uncertain:
  timeout, cancel or a `response.*` failure after sending; booked at the worst case until resolved), `released` (refused
  before sending, credit refusal or provider refusal with HTTP >= 400, per the MG-871 amendment 001 table in
  `keyRingCostWithoutUsage`, key_ring.cpp:502) and `unpriced` (usage reported but a class has no price; booked at the
  worst case, billed absent). The budget keeps its ledger shape: `held_unresolved` and `charged_worst` book the worst
  case with reason text naming the kind.
- **Truncated answers**: the resilience layer turns an answer cut at its output limit into the failure
  `response.truncated` (src/ai/provider/resilience.cpp:170). The MG-871 table keeps every `response.*` failure without
  usage reserved; the shared rule charges `response.truncated` at the worst case instead (it was answered, so it is
  billed), which is final rather than held. Other `response.*` failures stay held.
- **Rationale**: the budget's rule "HTTP >= 400 without usage: assumed not billed" (budget.cpp:495-496) and the ring's
  table disagree for server errors and overloads after sending; AC-5 asks for one rule. The ring's table is the more
  careful one and is already owner-reviewed (MG-871 amendment 001).
- **Risk**: the budget now books the worst case for some HTTP >= 400 failures it booked as 0. The MG-176 budget tests,
  `core.budget_estimate_vs_recorded` and `test_real_validation_budget` must be re-run; an expectation that encodes the old
  0 is changed in the same commit with the reason (stricter, never looser). No reservation, resend or key switch changes.

## R5 Key label of a record

- **Decision**: a thread-local "last used key label" set by `KeyRolloverProvider::send` after its preflight and read by
  the driver's account-label callback (`BudgetedProvider::setAccountLabel`, budget.h:259) through
  `keyRingLastUsedLabel()`.
- **Rationale**: the budget's `recordResult` runs on the same thread right after the inner send returns, so the label is
  exact even with several sending threads; `KeyRingSession::activeLabel()` may already have moved on after a rollover.

## R6 Per-key reconciliation

- **Decision**: `reconcileKeyRecords(records, KeyRingLedger)` sums, per key label, booked amounts of settled records
  (`charged_reported`, `charged_worst`, `unpriced`) and worst cases of `held_unresolved` records, and compares them with
  `keys[].spentMicros` and `keys[].reservedMicros` (key_ring.h:78-79) with no tolerance; each rollover record
  (key_ring.h:96-106) splits the records by time. A difference names the key and the amount.
- **Scope note**: the comparison covers the records of one run against the ring ledger's growth during that run; the
  driver writes the ring ledger's opening amounts as the first record line (`kind: opening`) so earlier spend is not
  counted as a difference.

## R7 Per-task figures

- **Decision**: the task is the driver's current cell label plus `req.role`; a refused or failed call stays in its task;
  run figures are integer totals, the attempted-task count and the quotient rounded half up (clarification 4).

## R8 Test placement

- **Decision**: one Qt-free program `tests/core_standalone/spend_record_check.cpp` with sub-cases `ac01`..`ac08`,
  registered in tests/privacy_provider.cmake like MG-1330's `uncached_equivalent_check` (lines 41-42), with an independent
  fixed-point answer key written in the test (plain `__int128`-free integer arithmetic, its own rounding), mock providers
  and planted records only.
