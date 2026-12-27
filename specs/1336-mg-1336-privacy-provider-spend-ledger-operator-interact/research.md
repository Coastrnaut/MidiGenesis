# Research: Operator spend reconciliation (MG-1336)

No NEEDS CLARIFICATION remained in the Technical Context; each decision below was read off the real code.

## R1. Where the per-request ledger state comes from

- **Decision**: a new pure `journalRequestDetails(bytes)` in the core journal module, built on the same line parser as
  `replay()`.
- **Rationale**: `BudgetJournal::readOut()` (src/ai/budget_journal.cpp:725) needs the journal lock and its `replay()`
  (budget_journal.cpp:255) appends quarantined lines to `<path>.quarantine`, so a reconciliation through it would write
  next to a paid run's ledger. It also folds held, reserved and charged into one `JournalRequest::micros`
  (budget_journal.h:57), losing the billed/unanswered distinction AC-3 needs.
- **Alternatives considered**: a second journal parser inside mg_evidence (rejected: two owners of one format would
  drift); extending `readOut()` (rejected: it stays a locked, possibly writing call).

## R2. Billing arithmetic

- **Decision**: integer micro-USD; each usage class `ceil(count * rate_micro_usd_per_mtok / 1e6)` through the existing
  `ceilCostMicros(tokens, Rational)` (budget_journal.h:40) with the rate expressed per token as `rate/1e6`; the batch
  discount a `Rational` factor applied to the summed classes and rounded up once; fees added as integers.
- **Rationale**: matches the B_ue rounding of MG-1153 (specs/1153-*/contracts/token-bound.md) so the two reports agree on
  the uncached-equivalent of a request; checked arithmetic refuses overflow.
- **Alternatives considered**: double USD as in `estimateCost` (src/ai/keys/budget.cpp:41) (rejected: float rounding
  differs from the provider at price boundaries; that is MG-1337's AC-3).

## R3. Tariff format

- **Decision**: a new `mg.spend_tariff/1` with one rate per class (input, cache_read, cache_write_5m, cache_write_1h,
  output), the priced tiers with a `batch` discount rational, and fees.
- **Rationale**: `mg.token_bound.prices/1` has a single input rate (token_bound.cpp:106-150) because B_ue prices every
  input-side token alike; billing needs the separate cache rates. The tariff also yields B_ue (plain input rate for all
  input-side tokens), so one file serves both amounts.
- **Alternatives considered**: reusing `ModelPrice` of budget.h (rejected: double, no tiers or fees, no date).

## R4. Independence of the checks

- **Decision**: the test's answer key is computed by its own small fixed-point formula from its own tariff constants;
  the planted faulty reconcilers live only in the test file.
- **Rationale**: a check that reuses the product's arithmetic cannot catch a shared error (lesson of MG-1337 AC-5).

## R5. Provider total precision

- **Decision**: the provider-total file names `unit_micros` (1 or 10 000); the lane billed total is rounded half up to
  it before an exact comparison (Clarifications).
- **Alternatives considered**: a free tolerance option (rejected: an operator could widen it until a lane passes).

## R6. Exit codes and refusals

- **Decision**: the MG-1023 table as token-bound: 0, 5, 7, 2, 3; sealed paths refused first
  (`spend_reconcile.forbidden_path`).
