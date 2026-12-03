# Research decisions: RP-084 (C12-R3)

## D1 Verification order
- **Decision**: identity (OpenAlex; Crossref for the ICPE DOI; USENIX page plus OpenAlex title search for OSDI 2022)
  → sha256 → locator read → decide → merge.

## D2 Directness (mechanism-specific)
- **Decision**: `direct` only where duplicate or resend behaviour after an uncertain failure is measured with an LLM
  in the loop (Exactly-Once, RetryBench, Verified Tool Calls). The ICPE outage study measures provider incident
  frequency, not the dispatch mechanism → `indirect`, scout label kept in `scout_directness`. OSDI 2022 → `indirect`
  (no LLM). The Microsoft incident study → contrary; directness recorded as verified. All `music_domain: false`.
- **Rationale**: review label rule (Li 2026 stays indirect) applied consistently.

## D3 Why test for context studies
- **Decision**: ICPE is merged only if its finding (recurrent provider incidents) supports the premise that uncertain
  failures occur in practice for LLM APIs; otherwise screened out as "context only, fails why test". Decision logged.

## D4 Dual-role studies
- **Decision**: Exactly-Once and Verified Tool Calls go in `links` (duplicates occur after timeouts; agents misreport
  success) and each adds a `contrary` entry (idempotency keys or verify-before-retry cut duplicates).
  The incident study's back-off finding goes in `contrary` only.

## D5 no_direct_search
- **Decision**: only if no candidate verifies as direct; trail tagged `RP-084 no-direct` (>= 6 queries, OpenAlex and
  Crossref: "LLM agent duplicate tool call retry", "idempotency LLM agent tool", "exactly-once LLM agent",
  "at-most-once LLM API", "timeout retry duplicate side effect agent", plus `cites:` chaining from Ramalingam and
  Vaswani).

## D6 Argument note
- **Decision**: <= 4 sentences: (1) after an exception the caller cannot tell whether the call ran (Birrell and
  Nelson) and effects that cannot be undone need output commit (Elnozahy et al.); (2) LLM agents duplicated in-flight
  writes after timeouts and often reported success (pending re-review), and blind retry violated goals in Li 2026; (3)
  together: record before dispatch, no automatic resend; (4) concession: idempotency keys and verify-before-retry cut
  duplicates while keeping progress, and back-off retry aids recovery, so no-resend is the choice when a billable LLM
  call has no idempotency guarantee and a manual resend remains possible.
