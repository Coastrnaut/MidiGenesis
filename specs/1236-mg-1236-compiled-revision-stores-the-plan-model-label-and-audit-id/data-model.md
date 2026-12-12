# Data Model

## PlanOrigin (mg::ws)
- `model`: string, provider label rules (1..128 printable ASCII, no space, `@` or backslash, not starting with `sk-`).
- `auditId`: int64, >= 1 (the MG-490 audit row seq).

## ChangeRequest.planOrigin (optional) — accepted only with kind `mgl_compile` (`ws.service.plan_origin`).
## RevisionMetadata.planOrigin (optional) — read from the commit record key `plan_origin` `{"model","audit_id"}`.
## CompileRequest.planAuditId (optional) — resolved to a PlanOrigin; errors `ws.plan.audit`.
## HistoryEntry.planOrigin (optional) — copied from the metadata.
