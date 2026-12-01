# Contract: provider audit log (MG-490)

Header `include/midigenesis/workspace/provider_audit.h`, namespace `mg::ws`. Qt-free.

| Operation | Effect | Errors |
|---|---|---|
| `ProviderAuditLog::append(entry)` | validates and appends; returns the sequence | ws.audit.text, ws.audit.hash, ws.audit.tools, ws.audit.usage, ws.audit.attempt (unknown attempt), ws.store.* |
| `link(seq, ResultLink{resultHash, candidate?, revision?})` | one-time link | ws.audit.entry, ws.audit.linked, ws.audit.result (blob missing), ws.audit.candidate, ws.audit.revision |
| `entry(seq)`, `entries(limit)` (oldest first), `forSession(label)`, `forResult(hash)` | reads | ws.store.* |
| `auditEntryFromExchange(binding, request, response, attempt?)` | builds an entry with MG-180 hashing, request-id redaction and outcome mapping (ok -> completed; failedBeforeSending -> refused; else failed) | - |

`ProviderAuditPort`: `append(entry) -> Result<int64>`; `DirectAuditPort(store)`, `QueuedAuditPort(queue)`.

`PersistentAuditProvider(inner, port, AuditBinding{sessionLabel, role, providerProfile}, attemptSource?)`: forwards,
then appends; a failed append increments `auditFailures()` and keeps the last error; the response is returned
unchanged.

Factory: `ProviderChainOptions::persistentAudit = {port, sessionLabel, role, providerProfile}`; layer
`persistent_audit` directly inside `audit`; attempt ids come from `persistent_budget` when present.
