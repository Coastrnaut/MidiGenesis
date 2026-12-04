# Contract: cancel and late results (MG-832)

1. `ModelProvider::resetCancel()`: default no-op. Decorators forward to their inner provider; adapters clear their own cancel flag. Never sends anything.
2. `BudgetedProvider::send`: if a cancel was observed during this send (or set before it began), the flag is cleared and `inner.resetCancel()` is called before returning. A cancelled request is never re-issued.
3. `ProviderChain::send`: after a send during which `cancel()` was called, `top.resetCancel()`.
4. Composer session: `cancel()` and destruction cancel the provider request in flight (once, via the run's provider binding); status after an in-flight cancel: "...outcome is unknown and may be charged; it is not resent."
5. Role: `kRoleDeadlineMs = 300000`; an ok answer later than `maxMillis` is used and `Provenance::lateMillis` is set; error answers are unchanged.
6. No new failure codes and no new CLI exit codes: cancels reuse `budget.cancelled` / `provider.cancelled`; late answers are not failures.
