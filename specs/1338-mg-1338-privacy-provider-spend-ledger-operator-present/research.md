# Research: What the operator sees of spend (MG-1338)

## R1 AC-1 and AC-5 are already met

- **Decision**: alias the ledger names onto MG-3080's checks. AC-1 ("every cell matches the answer key; a mock run costs
  0 USD") is the shipped-host case `mg3080_audit_cost_check host` (MG-677 mock audit through the real studio host;
  the result must carry the cost block, so a skipped cost step fails). AC-5 ("unknown costs marked upper bounds") is
  sub-case `ac1` (per-cell answer key; an unpriced call is an upper bound only with a ceiling, else unbounded).
- **Rationale**: the brief says to name the existing file and test instead of new scope; the ledger's planted failure
  ("the step skipped") is what both checks already catch.
- **Note**: AC-5's "marked upper bounds" is read as MG-3080's rule (upper bound with a ceiling, unbounded without one);
  a reading that every unknown cost must carry a number would contradict MG-3080's passed acceptance and is not taken.

## R2 Duplicate role budgets

- **Decision**: fold key = ASCII lower case of the role with leading and trailing spaces removed; a group of two or
  more role budgets of one session with the same key is a duplicate. Diagnostic `studio.budget.duplicate_role` with
  `session`, `key` and `roles` (as stored, sorted). Only case and outer spaces fold (spec Edge Cases).
- **Rationale**: exact duplicates are refused today (`ws.budget.exists`, provider_budget.cpp:180, and the unique index);
  case and space variants are not, so they are the duplicate state the view can meet.
- **Alternatives**: refusing new variants at `setRoleBudget` (a write-path change; out of scope for a "show" id and it
  would not report existing ones); Unicode case folding (roles are labels of 32 printable characters; ASCII is enough).

## R3 Held reservations

- **Decision**: read the share's spend file line by line as `spendPending` does: a `dispatch` line without a later
  `result` line for the same `id` is held. Fields: `id`, `utc` (missing on old lines), `worst_usd` → micro-USD via
  `worstMicrosOf`, `role`, `provider`. Resolution from the journal (`<spend file>.journal`) through MG-1336's pure
  `journalRequestDetails(bytes)` matched by request name: a final settle → `journal_settled` (the existing step is
  `real_validation spend-total --spend-file F --reconcile-spend ID`); reserved/dispatched/uncertain →
  `awaiting_result` (the operator checks the provider's usage; never resent); journal unreadable or without the request
  → `journal_missing`.
- **Rationale**: the spend file is the share's own record (dispatch lines, real_validation.cpp:1220-1236); the journal
  is the durable settle record (MG-1079/MG-1134).

## R4 Ring apart from the shares

- **Decision**: print `reserved_by_key[]` (`label`, `reserved_micros`) from the key-ring ledger; held share requests
  with `provider == "claude"` are attributed to the ring (the ring route is the only cloud route of the shares); the
  difference ring reserved minus attributed is `unattributed_micros` (>= 0) or `overattributed_micros` (> 0 when the
  share holds more than the ring).
- **Rationale**: the ring ledger keeps only per-key amounts (include/midigenesis/ai/key_ring.h:78-79), so a per-request
  ring list can only be built by attribution; showing the remainder keeps the aggregate honest. MG-1377's open
  carry-overs are listed by their id when that field exists (old ledgers: none).

## R5 Per-song cost (split)

- **Decision**: build on MG-1376's `acceptedCosts()`: attempted songs = accepted + discarded cells (MG-1376's
  `discards.cells`); per attempted = total / attempted, per accepted = MG-1376's `per_accepted_song`. Latency: per
  attempt `ended_at - started_at` seconds (attempt records), per accepted song the sum over its attempts; nearest-rank
  p50 and p90. Route from `route_actual`; local-compute routes (`cli`, `mock`) stay in every count with their cost and wall time.
- **Rationale**: no second pricing; the planted failures (attempts-only division, dropped local compute) are exactly
  what the denominators and route rows prevent.

## R6 Tests

- AC-3 in-process through `mg_studio_cli` like `refused_proposals_check.cpp`; AC-4 a Qt test on `mg_real_validation`
  calling `spend-total --mock yes --key-ring-ledger F` on planted files (the authz test already runs spend-total that
  way, tests/qt/test_real_validation_authz.cpp:256); the split's AC-2 a Qt-free program on planted run folders.
