# Research: MG-171 Network consent

## R1 Enforcement point

- Decision: enforce in the service layer as a provider decorator; the dialog only records choices.
- Rationale: CLAUDE.md "consent" hard rule and threat T09 ("explicit per-provider consent before the first remote call"); a UI-only check could be bypassed by a new caller.
- Alternatives: check inside each adapter (rejected: duplicated logic, easy to forget for new providers).

## R2 Consent identity and storage

- Decision: key = provider | destination | model; persistent grants in per-user settings under a SHA-256 prefix of the key with the key as value (self-verifying, no secrets); session grants in memory.
- Rationale: consent must be specific to destination and model (spec US2); S076 (MCP security best practices, accessed 2026-11-30) recommends showing exactly what will happen and obtaining explicit consent.

## R3 Revocation semantics

- Decision: revocation listeners on the store; the gated provider cancels its inner provider (transports poll the cancel flag every 25 ms) and stays revoked; queued work re-checks before starting.
- Rationale: acceptance "revoke cancels queued work"; reuse of MG-167/168 cancellation.

## R4 Disclosure content

- Decision: destination, provider, model, data categories (prompt text, symbolic composition summary, tool names/schemas; no audio), output-token and per-session request limits, cost note without currency figures.
- Rationale: S074 decision "no shipped price constants"; S072 retention facts are restated by the privacy page (MG-292), not hard-coded here.

## R5 Default answer

- Decision: "Do not allow" is the default button; Esc/close = refusal; "this session only" pre-selected among the allow scopes.
