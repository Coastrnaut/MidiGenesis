# Contract: provider budget ledger (MG-485)

Header `include/midigenesis/workspace/provider_budget.h`, namespace `mg::ws`. Qt-free, network-free.

## ProviderBudgetLedger(WorkspaceStore&, IdGenerator&, Clock)

| Operation | Effect | Errors |
|---|---|---|
| `openSession(label, limits)` | returns the session budget for `label`, creating it with `limits` when absent | ws.budget.label, ws.budget.limits, ws.store.* |
| `setRoleBudget(label, role, limits)` | creates the role budget under the session (one per role) | ws.budget.no_session, ws.budget.role, ws.budget.exists, ws.budget.limits |
| `reserve(ReservationRequest)` | one write transaction: check role then session limits against charges + open reservations + this one; insert attempt `reserved` | ws.budget.no_session, ws.budget.exceeded (message names the dimension and budget kind), ws.budget.cost_unknown, ws.budget.text, ws.store.read_only, ws.store.* |
| `markDispatched(id)` | reserved -> dispatched | ws.budget.attempt, ws.budget.state |
| `settle(id, Settlement)` | final state + usage per the charging table | ws.budget.attempt, ws.budget.state, ws.budget.usage |
| `recoverInterrupted()` | every reserved/dispatched attempt -> uncertain; returns the count; sends nothing | ws.store.* |
| `usage(label[, role])` | totals computed from stored rows | ws.budget.no_session, ws.budget.role |
| `attempts(label)` | attempts of the session, creation order | ws.budget.no_session |

Limits: `{maxRequests, maxInputTokens, maxOutputTokens, maxCostMicros, currency}`; 0 = unlimited; negative refused.

## ProviderBudgetPort

`reserve`, `markDispatched`, `settle` with the ledger's semantics. `QueuedBudgetPort(WriterQueue&)` runs each call as a
writer-queue job and waits for it; `DirectBudgetPort(WorkspaceStore&)` runs on the caller's thread.

## PersistentBudgetProvider(inner, port, binding{sessionLabel, role, providerProfile}, prices)

1. Builds the reservation: input = `estimateInputTokensUpperBound(req)`, output = `req.maxTokens`, model = request
   model or the binding's default, cost = ceil(worst-case estimate x 1e6) when priced, else unknown.
2. Refused or unstored reservation -> returns failure `budget.persistent_refused` (kind LimitExceeded, not retryable)
   or `budget.persistent_unavailable` (kind PolicyRefused); the inner provider is not called.
3. `markDispatched` failure -> settle failed_unsent, return `budget.persistent_unavailable`; not sent.
4. Forwards; settles: ok -> completed; failure with `failedBeforeSending` -> failed_unsent; Cancelled kind ->
   cancelled; other failure -> failed_sent. Reported usage when `usage.reported`.
5. A settle failure leaves the attempt dispatched (recovered as uncertain later) and does not alter the response.

## Factory binding (mg_qtsupport)

`ProviderChainOptions::persistentBudget` = `{std::shared_ptr<ProviderBudgetPort> port, sessionLabel, role,
providerProfile}`; when set, layer `persistent_budget` sits directly below `budget`. Absent: chains unchanged.
