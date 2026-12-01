# Research: MG-463 Cost and token view

## R1 - Reported vs estimated

- **Decision**: Tokens are "reported" only when the provider returned usage; otherwise the counted value is the worst-case
  reservation and is labelled an estimate. Costs are always estimates from the person's prices (or unknown).
- **Rationale**: S831 (Anthropic token counting): pre-send token counts are estimates and may differ from the usage the
  Messages API reports (S065 `usage` object); billing follows the provider's counts. S074 (pricing) is per model and can
  change, so a locally computed cost is an estimate, never the bill.
- **Alternatives**: label local cost as "spent" (rejected: overclaims; the bill is not known locally); hide attempts
  without usage (rejected: they may have been charged).

## R2 - Unknown is not zero

- **Decision**: Unknown costs print "unknown"; totals with unknowns are lower bounds with a count; remaining cost is an
  upper bound.
- **Rationale**: autocreator.md section 6 ("Unknown provider costs/usage labeled unknown"); S396 plain explicit messages.
- **Alternatives**: treat unknown as zero (rejected: understates spend); refuse to show totals (rejected: hides known data).

## R3 - One computation

- **Decision**: Reuse the ledger's `attemptCharge`/`sumUsage` so the view and admission can never disagree; held = open
  attempts' charges; remaining = limit - all charges.
- **Alternatives**: separate view arithmetic (rejected: two authorities).

## R4 - No reset

- **Decision**: Budget periods are keyed by session label in the workspace, independent of provider and process; a provider
  switch adds attempts to the same period; only an explicit MG-494 renewal opens a new period, and the old one stays
  visible.

## Sources

S831 (new), S065, S074, S396 (existing).
