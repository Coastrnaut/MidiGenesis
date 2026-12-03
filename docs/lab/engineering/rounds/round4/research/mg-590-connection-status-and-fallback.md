# MG-590 Connection status and fallback: research notes

Source (read-only page read on 2026-12-01): **S1042** W3C, "Understanding Success Criterion 4.1.3: Status Messages"
(WCAG 2.2). Existing sources reused: S714 (Qt accessibility announcements, MG-537).

| Decision | Basis | Alternative rejected | Test |
|---|---|---|---|
| Status as status-bar text, keyboard reachable, accessible description = text | S1042: status messages must reach assistive technology without receiving focus | colour-only badge; modal dialog on failure (a change of context) | `test_connection_status_indicator` startsOfflineWithoutRetry |
| Fallback announced through the MG-537 alert center, assertive for failures | S1042 Situation B (errors and warnings are status messages); S714 announcement events | silent fallback; a message box | `core.connection_status` failure table; `test_ai_connection_wiring` realSendsFeedTheStatus |
| Pauses follow `decideFailover` (MG-493) | one rule for the pause log and the status | a second, diverging classification | `core.connection_status` MG-493 agreement |
| Retry = one check of the same provider, never a resend | CLAUDE.md (no automatic resend of uncertain requests, no silent provider switch); MG-494 retry ownership | resending the last request; automatic periodic re-checks | retryChecksSameProviderOnce (indicator, wiring) |
| Feed from a factory outcome observer, no new layer | MG-482 chain layer lists are pinned by tests | a new chain layer; parsing status texts | `test_provider_factory_outcome` (layers unchanged) |

Limitations:

- The Claude Retry check needs the MG-587 key check (parallel feature); until it is wired the next AI request reports
  the outcome and the status stays "connecting" meanwhile.
- No screen-reader session was run by this work (automation is not user research); announcements are checked through
  the alert history and the accessible properties only.
