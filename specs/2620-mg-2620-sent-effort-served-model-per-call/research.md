# Research: MG-2620

## Decision 1: the adapter reports the effort, not the audit layer guessing it
- **Decision**: `StructuredResponse::sentEffort`, set by the adapter that built the body.
- **Rationale**: only the adapter knows its configured effort (Claude's comes from the connection setting, not the
  request); the audit layer must not infer it from settings that may have changed (MG-1228 rule: values at send time).
- **Alternatives**: read the effort from provider settings in the audit layer (rejected: settings can change between
  calls; not what was sent).

## Decision 2: "sent" means handed to the transport
- **Decision**: set after `guardedPostJson` returns (any result), not on refusals before it.
- **Rationale**: matches the existing payload-gate boundary (MG-487): nothing before it leaves the process.

## Decision 3: new always-written field `effort_sent` (null when none)
- **Decision**: add to `kAuditRecordFields`, update the documented list (docs.audit_fields keeps them equal).
- **Rationale**: a reader must tell "none sent" from "older audit"; older audits read as null.
