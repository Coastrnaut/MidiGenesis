# Research: MG-590 Connection status and fallback

Source: S1042 W3C, "Understanding SC 4.1.3: Status Messages" (WCAG 2.2), read 2026-12-01. Existing: S714 (Qt
accessibility announcements, MG-537).

## R1 Accessible status
- **Decision**: status as text in a keyboard-reachable status-bar label whose accessible description equals the text;
  changes announced through the MG-537 alert center (announcement event, assertive for errors, polite otherwise),
  without moving focus.
- **Rationale**: S1042: status messages must reach assistive technology without receiving focus; errors and warnings
  are status messages too.
- **Alternatives**: modal dialog on failure (a change of context; interrupts work); colour-only badge (fails 1.4.1).

## R2 Failure mapping
- **Decision**: reuse `decideFailover` (MG-493) for pauses; map the rest by failure kind (spec clarification 3).
- **Rationale**: one rule for "pause" across the workspace pause log and the status bar.

## R3 Retry semantics
- **Decision**: Retry = one connection check of the same provider; never a resend (MG-494: retries of requests are new
  journal attempts under the durable policy, chosen by the person in the pause resolution, not by the status bar).
- **Alternatives**: automatic periodic re-checks (unrequested traffic; rejected); resend the last request (uncertain
  requests must not be resent automatically, CLAUDE.md).

## R4 Feed
- **Decision**: optional outcome observer on `ProviderFactory`, copied into each chain; called around `send()`.
- **Alternatives**: a new chain layer (changes MG-482 layer lists and their tests; rejected); parsing composer status
  texts (fragile).
