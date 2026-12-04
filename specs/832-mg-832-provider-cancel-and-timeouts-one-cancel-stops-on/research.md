# Research: MG-832

## R1 Where to make cancel per request
- Decision: consume the cancel at the end of `BudgetedProvider::send` and propagate `resetCancel()` down the chain; chain resets its top after a cancelled send.
- Rationale: BudgetedProvider is in every studio chain and is Qt-free (core test possible); adapters keep their own sticky flags, so a reset must reach them.
- Alternatives: drop the cached chain on cancel (touches ai_connection.cpp, owned by MG-828 now; leaves other cached users); reset at the start of each send (loses a cancel pressed just before the worker starts, so a request the person cancelled would be sent).

## R2 Composer cancel
- Decision: `CancellationSignal` + `bindProvider` per run (existing MG-371 primitive), tripped by `cancel()` and the destructor.
- Rationale: reuses the contract (provider cancel called once), no new mechanism.
- Alternatives: call `provider_->cancel()` directly (works but duplicates the binding semantics).

## R3 Late answers
- Decision: deadline default 300 000 ms; late ok answers kept with `lateMillis`; injected clock in `ProviderBudget`.
- Rationale: provider timeouts already bound the wait; discarding a complete paid answer has no benefit.
- Alternatives: derive the deadline from the chain timeout (needs provider_factory API, MG-833 area).
