# Data Model: MG-1368

- `StructuredRequest.stableContextTurn`: optional index (0-based) into turns; never serialised; hashed as "stable_turn"
  only when cachePrefix is true.
- `AuditRecord.cache` (optional JSON "cache"): {"prefix": true, "kind": "ephemeral", "marked": [..]} where marked is an
  ordered subset of "system", "tools", "turn:<n>"; absent when caching is off or the route is not Claude.
