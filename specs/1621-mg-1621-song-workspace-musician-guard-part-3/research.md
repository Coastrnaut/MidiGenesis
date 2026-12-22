# Research: MG-1621

- Decision: keep 2000 bytes and cut on whole keys with "+<m> more". Rationale: no stored-schema change; the count stays exact. Alternative:
  store all keys in a side table (rejected: schema change for a rare case).
- Decision: the new check is separate from MG-745's. Rationale: the ledger names its own test; MG-745's check stays the history of that id.
