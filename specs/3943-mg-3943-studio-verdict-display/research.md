# Research: MG-3943

## R1 Which verdict and record
- Decision: the last record of the provider chain's in-memory `SessionAudit` after each call.
- Rationale: it carries `effortAccepted` and the in-memory `usage.reasoningReported` flag the reasons need; the
  workspace audit log (MG-490) has no verdict field (a core change, out of scope).
- Alternatives: read the saved audit file (no breakdown flag after saving); recompute the verdict in the studio
  (could drift from the core; ledger AC-3).

## R2 Reasons
- Decision: build the reasons from the record's `effortSent`, `usage.reasoningReported` and `usage.reasoningTokens`;
  the verdict word is `effortAccepted` as recorded.
- Rationale: the core decides; the studio only explains the inputs it used.

## R3 Empty verdict
- Decision: "not audited" with the reason "This call handed no reasoning setting to a local server."
- Rationale: ledger AC-2; an empty verdict must never look like a pass.
