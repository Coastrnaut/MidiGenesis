# Research: MG-1291

## R1 Where the rule lives
Decision: the OnlineOfferPolicy (one rule for contact, already called before every window send). Three other ways of the window
to a provider (compose dialog, composer session, connection check) never ask the policy, so the window keeps the last
recipient in its consent store and one function, `confirmRecipient`, checks all four.

## R2 First recipient of a session
Decision: no extra disclosure. The accept and consent flow already presents it (MG-585 offer, MG-171 dialog).
Rationale: existing tests and flows are kept unchanged, and the risk the ledger names is the switch with an existing grant.

## R3 Model on ProviderTarget
Decision: add `model` with a new `sameRecipient`, and leave `sameTarget` as it is, so the provider-mismatch rule
(`offer.provider_mismatch`) stays as it is.

## R4 Planted faults (modes of the check)
- P1 stale disclosure: the check acknowledges the old recipient's disclosure after the switch and asserts refusal. The
  mode replaces the acknowledge rule with one that ignores model and destination, and the check must then fail.
- P2 implicit fallback: the mode replaces mayContact with a rule that allows the configured cloud recipient while in
  Fallback without an accepted offer. The check counts cloud mock sends after a decline (expects 0) and must then fail.
