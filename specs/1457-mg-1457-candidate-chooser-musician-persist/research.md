# Research: MG-1457
- Decision: opt-in option, default off. Rationale: stored runs, the CLI and gates replay byte-identically. Alternative: always salvage (changes error semantics for every caller).
- Decision: read-only store as the planted failure. Rationale: `MemoryWorkspaceStore::setReadOnly` is an existing public control and gives a real stage-ending `ws.service.read_only`; a stale head is not an error (`runParallelBatch` reports `baseMoved`). Alternative: a test hook in the workflow (rejected: test seam in product code).
- Decision: kept drafts are named, not copied. Rationale: they already exist durably.
