# Research: MG-497 Candidate browser

- Decision: independent facets (task, branch, section, provider, status) whose values come from the stored rows, combined
  by intersection. Rationale: S880 (NN/g, filters vs facets) - faceted navigation is a set of filters, one per aspect of
  the content, that also shows what is available to narrow by. Alternatives: a single free-text search (rejected: not
  exact, cannot prove accuracy); one status tab strip (rejected: covers one aspect only).
- Decision: status derived only from durable decisions plus the base/head comparison. Rationale: the approval inbox
  (MG-454) uses the same records; no separate status store can drift. Alternative: store a status column (rejected:
  second authority, needs migration).
- Decision: enumerate candidates from the append-only candidate events, not from sessions. Rationale: every stored
  candidate is listed, even when its session is gone or damaged. Alternative: walk sessions -> tasks -> candidates
  (rejected: misses free-standing candidates).
- Decision: section label = base song section whose bar range equals the task region, else "bars a-b" or "whole song".
  Alternative: parse the plan key (rejected: keys are not user-facing names).
