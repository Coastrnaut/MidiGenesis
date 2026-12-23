# Research: MG-2983

- Decision: effective route from `RoutingTable::select(role, task)`.
  Rationale: it is the dispatcher's own precedence (task > role > default) and already forces offline-only roles offline, so
  the record cannot disagree with what the dispatcher sends. Alternatives: re-implementing precedence; rejected (drift).
- Decision: profile settings from `ProviderProfileRegistry::find`; not found = `missing` plus a problem.
  Rationale: MG-484 never substitutes a provider; the record must not either.
- Decision: repair turns derived from ordered answer attempts per role.
  Rationale: the existing `RetryReport` keeps message strings only (no code or path) and changing `requestPlan` would alter a
  passed feature's prompt bytes; the caller passes attempts with the rejection's code, path and message, and the record
  checks completeness. Alternatives: parse `RetryReport` strings; rejected (no path, fragile).
- Decision: role rows use the coordinator run order limited to the session roles plus the review step (as MG-2826).
