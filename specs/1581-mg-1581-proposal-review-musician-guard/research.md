# Research: proposal review guard (MG-1581)

- Decision: per-operation replay with the MG-365 check. Rationale: the same rules that decide a whole proposal's rebase
  decide each part; no second clash definition. Alternative: diff cells between versions by hand; rejected (would drift
  from MG-365's lock, track and id rules).
- Decision: records as append-only events (`proposal.partial`, `proposal.declined`). Rationale: matches MG-365
  `candidate.conflict` and MG-593 `plan.llm.adopted`; history keeps who decided.
- Decision: AC-4 reuses MG-593/MG-674. Rationale: already passed; only the ledger test name is new.
