# Data Model: MG-2986

- **ReceiptInput** (additions): `nativeFallback` (bool, default false), `alternate` (optional `ReceiptAlternate`).
- **ReceiptAlternate**: `proposed` (complete RevisionEnvelope, same checks as the main), `provenance` (JSON object,
  <= 4000 bytes after the journal's keys are added).
- **Receipt** (additions): `alternateCandidate`, `alternateProposal` (optional ids).
- **Provenance keys** written by the journal: main `source: "native_fallback"` (only when nativeFallback),
  `alternate: <cnd id>` (only with an alternate); alternate `source: "provider"`, `alternate_of: <cnd id>`.
- **Event** `candidate.received` (additions, only with an alternate): `alternate_candidate`, `alternate_proposal`.
- Rules: alternate without nativeFallback -> `ws.journal.invalid`; caller-written link key -> `ws.journal.invalid`;
  alternate failing any check -> `ws.journal.invalid`, nothing stored. Without an alternate and without nativeFallback:
  stored exactly as before. nativeFallback without an alternate: only `source: native_fallback` is added.
