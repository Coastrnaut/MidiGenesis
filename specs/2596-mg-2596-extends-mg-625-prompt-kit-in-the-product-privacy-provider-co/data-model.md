# Data model: MG-2596

- `AuditRecord.effortAccepted` (string): "" (no verdict) | "honoured" | "ignored" | "unknown". JSON `effort_accepted`,
  written only when non-empty; set only when provider_kind is local-compatible, the record is not mock and effort_sent is
  non-empty.
