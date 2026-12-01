# Contract: provider failover policy (MG-493)

## `mg::ai` (failover_policy.h)

- `enum class FailoverAction { None, KeyFailover, Pause, Fail }`, `enum class PauseReason { RateLimited, SpendLimit,
  Overloaded }`, `enum class PauseChoice { WaitAndRetry, ContinueOffline, SwitchProvider, Cancel }` with names.
- `FailoverDecision decideFailover(const ProviderFailure&, bool keyFileAccountActive)`: fields action, reason,
  retryAfterMs, choices, explanation, and the invariants `automaticRetry == false`, `accountSwitchAllowed` only for
  KeyFailover, `remoteFallbackAllowed == false` always.

## `mg::ws` (provider_pause.h)

- `ProviderPauseLog(WorkspaceStore&)`: `record(attempt, decision)` (ws.pause.reason when not a pause, ws.pause.attempt,
  ws.pause.exists), `pending()`, `resolve(attempt, PauseResolution, Actor)` -> `PauseOutcome{choice, newAttempt?}`
  (ws.pause.not_authorized, ws.pause.missing, ws.pause.resolved, ws.pause.profile, ws.pause.consent, and ledger errors
  for wait-and-retry, e.g. ws.budget.exceeded).
- `ProviderPausePort` (`record`), `DirectPausePort`, `QueuedPausePort`.
- `FailoverPolicyProvider(inner, PausePort*, attemptSource, keyFileActive)`: on a pause, the returned failure has
  `retryable = false`, `retryAfterMs` kept for display, and the message ends with the choices; the pause is recorded
  when an attempt id and a port exist; `lastDecision()`.

## Factory

`ProviderChainOptions::failoverPolicy = {std::shared_ptr<ProviderPausePort> port}` (port may be null) -> layer
`failover_policy` between `budget` and `persistent_budget`.
