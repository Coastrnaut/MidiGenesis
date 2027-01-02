# Research: MG-4613

## R1 Field or doc fix
- Decision: the field (step B after the owner's yes); doc-only fallback if declined.
- Rationale: LM Studio's "Require Authentication" answers 401 without a token (the guide's own text); the reader already
  exists (src/qt/localserver.cpp:111-124), only a writer is missing.
- Alternatives: doc fix only: smaller, but the documented capability goes away.

## R2 Where the field goes
- Decision: the AI settings page, local server section, beside Save and Remove local connection.
- Rationale: Remove local connection there already deletes the token (src/qt/ai_account.cpp:63-77); one place to add and
  remove.

## R3 TLS
- Decision: refuse plain http off loopback.
- Rationale: CLAUDE.md "Enforce TLS"; loopback traffic never leaves the computer.

## R4 Validation
- Decision (2026-12-26): trim; 1 to 512 characters from `!` to `~`, the same check in every store.
- Rationale: an HTTP header value must not hold line breaks (header injection); the limit keeps pasted files out.
  The stores checked tokens as Claude keys (20 to 512), so a short token of a server of one's own could never be stored,
  while the in-memory store of the tests took everything.
