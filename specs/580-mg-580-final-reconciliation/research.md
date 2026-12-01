# Research: MG-580 Final reconciliation

No new external source (feature map rationale). Inputs: the MG-301 tool and its suite, the ledger `round3` block
written at activation (`docs/round3/ledger-append.json` provenance), MG-571 release readiness, the evidence index and
owner review generators.

## D1 Scope from the ledger declaration

- Decision: `round3.baseline_count + round3.new_count` sets the last ID when both are integers.
- Rationale: the declaration is the activation record; reading it keeps MG-301 fixtures (no block) on the old scope
  without a flag and makes an inconsistent count visible (unexpected IDs).
- Alternatives: count ledger records (would accept a truncated ledger); a `--scope` flag (the lead's CTest and
  `write` would need new arguments, and a forgotten flag would silently reconcile only 301).

## D2 Freshness of generated indexes is a next action

- Decision: stale evidence index and owner review produce next actions; a missing ID in the index is an error.
- Rationale: they are regenerated after each ledger record; staleness is a timing state, a missing ID is a defect.

## D3 Readiness reported, not decisive

- Decision: include the MG-571 verdict and release HOLD; only its integrity errors fail the reconciliation.
- Rationale: completeness is about gates and evidence; readiness no-go areas (performance targets, CI) are known
  limitations, already recorded, and must not be hidden or turned into a fake failure of the identifier reconciliation.
