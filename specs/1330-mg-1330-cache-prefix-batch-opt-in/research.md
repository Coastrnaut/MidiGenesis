# Research: MG-1330

No outside source was fetched for this version. Facts come from the repository.

1. **Where the caching flag is set**. Decision: in `ProviderChain`, before its first layer. Rationale: audit, budget and
   adapter then see one request. Alternative: in the adapter, rejected because the audit fingerprint would not record it
   (FR-004).
2. **Worst-case cost with caching**. Decision: the higher of all input at the input price and all input at the cache-write
   price; unknown when a cache price is missing. Rationale: a cache write can cost more than plain input, so the old check
   could let a request pass a limit it breaks, and after the reply the cost would turn unknown.
3. **Uncached-equivalent**. Decision: the definition of MG-1153 (every input class at the uncached input rate, output at
   the output rate). Rationale: one definition for studies and studio.
4. **The counter's place**. Decision: computed from the budget ledger's attempts. Rationale: it cannot disagree with what
   was booked, and the ledger type is unchanged.
5. **Allowance**. Decision: the person's session cost limit. Alternative: a new setting, rejected because a second money
   limit is easy to misread; the person's limit then means the same with and without caching.
6. **Work submitted but not yet booked**. Decision: the sender adds its worst case to the spent totals until the results
   are booked. Rationale: otherwise a second batch could pass the same limit.
7. **Privacy and untrusted replies**. Decision: run each request through the existing privacy filter with a capturing inner
   provider, and each reply back through it and the existing reply check. Rationale: the same code as a normal send.
8. **Study rows**. Decision: test only. The writer (`usageRow`) and the reader (`mg_evidence token-bound`) already do it.
