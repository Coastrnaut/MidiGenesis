# Research: MG-1314

## R1 Which rule decides billed or booked
- Decision: a new `chargeBasis(const ProviderAttemptRecord&)` in src/workspace/provider_budget.cpp, written from the same
  branches as `attemptCharge` (provider_budget.cpp:84): released when `failed_unsent` or cancelled before sending;
  booked when `attemptCharge` charges the reservation (reserved, dispatched, uncertain, cancelled after sending, usage
  not known, or usage known but no reported cost while a reservation cost exists, line 110 falls back to it); billed
  otherwise (completed or failed after sending with usage known and the charge taken from the reported cost, or with no
  cost known at all).
- Rationale: the split must add up to the existing combined figure (FR-003); one rule for charge and label.
- Alternatives: reuse `chargedAtReservation` of cost_token_view.cpp:18 (it treats a cancelled-after-send attempt with
  reported usage as reported, while `attemptCharge` charges it at its reservation; using it would break FR-003, so it is
  rejected; the mismatch in the view's token-source label is pre-existing (the view labels a cancelled-after-dispatch attempt with reported usage as reported tokens, while `attemptCharge` charges its reservation), not changed here).

## R2 Where the split is computed
- Decision: `spendSplit(const std::vector<ProviderAttemptRecord>&)` beside `sumUsage`, returning billed and booked
  `SpendGroup`s plus a released count; `costTokenView` stores it in `CostTokenView.split`; `sessionJson` of `budget show`
  calls it on the attempts it already reads; `ActivityCost` copies it from the view.
- Rationale: one function for every display; the test compares all three against an independent sum.

## R3 Wording of the totals text
- Decision: `totalsText` becomes "... cost: billed X (from reported usage, N attempts); booked worst case Y (held at
  reservation, M attempts); total counted Z estimate from your prices ..." with "(a lower bound: k attempts have an
  unknown cost)" after each group that has one; the closing "The provider's bill is not known here." stays.
- Rationale: keeps the words existing tests look for ("estimate", "lower bound", "USD", "recorded attempts", "bill is not
  known") so core.cost_token_view, test_cost_token_panel and test_composer_journey keep passing.

## R4 Command-line fields
- Decision: `usage` of each `budget show` session gains `billed` {attempts, cost_usd, unknown_cost_attempts} and `booked`
  {attempts, worst_case_usd, unknown_cost_attempts}; `known_cost_usd` stays as it is (the combined figure). The row's
  result schema text in studio_provider.cpp:905 names the two objects.
- Rationale: additive JSON keeps older readers (r6_studio_provider_check:343 reads `known_cost_usd`).
- Alternatives: rename `known_cost_usd` (breaks readers, rejected).

## R5 Planted failure
- Decision: the test carries a planted display that prints only the combined figure; the check that requires two
  separate amounts (matching the independent sums) must report it as a failure, so the test proves it catches AC-1's
  failure mode.

## R6 Old route
- Decision: nothing stored; a workspace written before this feature has the same rows and gets the split; the combined
  figures are byte-identical to today.
