# Research (MG-1260)

## Decision 1: link spend to proposals through an opt-in session on role run

- Decision: `role run --session LABEL` wraps the provider in `ws::PersistentBudgetProvider`; attempt ids are collected
  per call and stored on each staged proposal of that run.
- Rationale: today role runs are not charged at all (cost_usd 0, no ledger), so no refused proposal can have spend; the
  existing decorator gives reserve/dispatch/settle with the MG-833 per-role attribution.
- Alternatives: charging every role run (rejected: changes behaviour of existing runs and needs a session); deriving
  spend from timestamps (rejected: not exact).

## Decision 2: refusal as an event, not a state

- Decision: `studio.proposal.refused` event; proposal state stays staged; the latest of refused/accepted/rejected
  decides whether it is listed.
- Rationale: a stale refusal is recoverable (accept again with a fresh base); state reader already ignores other kinds.

## Decision 3: pricing for mock/replay

- Decision: a zero-price entry for the request model and the provider's reported model, so the cost is known 0 USD and
  admission under a cost limit works; tokens come from the mock's reported usage.

## Decision 4: listing

- Decision: lines under each session in `budget show` (`refused_proposals`, `refused_proposals_total`); `usage`
  untouched so totals stay comparable with earlier output.
