# Research: MG-487 Payload inspector

Sources: S436 (FIPS 180-4), S437 (OWASP LLM02:2025), registered in docs/research/sources.json. MG-179 research
(redaction, retention disclosure) remains the basis for what the preview contains.

## Decision 1: bind the digest of the exact body bytes
- Decision: SHA-256 of the transmitted body plus the URL; single use; checked in the adapter right before transmission.
- Rationale: S436 says a digest detects any change to the message after it was computed. Checking at the last point before the transport covers every layer above (privacy, budget, failover).
- Alternatives: compare request objects (rejected: misses builder differences); canonical JSON comparison (rejected: the bytes are what leaves, so canonicalisation adds risk without benefit).

## Decision 2: preview from the chain itself
- Decision: `ProviderChain::previewPayload` uses the chain's own configuration and privacy policy.
- Rationale: A preview built from a separately assembled configuration can diverge, for example the earlier streaming flag.
- Alternatives: keep only the free functions (rejected for UI use; they stay available for tests and tools).

## Decision 3: show the minimized payload and let the user change sharing
- Decision: the inspector shows the redacted body, masked headers, destination and retention summary, offers the title and track-name toggles, and re-renders on change.
- Rationale: S437 recommends sanitization and minimization plus user transparency about what is sent and kept.
- Alternatives: a summary of categories only (MG-171 consent text) (rejected: it does not show the actual data).
