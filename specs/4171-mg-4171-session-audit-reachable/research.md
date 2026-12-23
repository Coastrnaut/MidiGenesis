# Research: MG-4171 part A

## R1 Which redaction
- Decision: `redactSurfaceText` (include/midigenesis/ai/redaction_surfaces.h), the one free-text redaction already used
  for the answer text and request text of this transcript (audit.cpp:55-56, 388).
- Alternatives: `redactText` directly (would split the surfaces again, against MG-3474).
- Changed 2026-12-23 for tool call inputs: `redactJson` (privacy.h), the rule sanitizeRequest already used. Free text keeps
  `redactSurfaceText`. Both call `redactText` for a string, so a value without a credential name is redacted as before.
- Why not the text scan over the written JSON: it knows the names only in their exact spelling (`access_token`, not
  `accessToken`) and replaces only strings, so a number or an object under `password` would stay.

## R2 Which parts of a tool input
- Decision: string values at any depth; keys, numbers, booleans and null unchanged. Changed 2026-12-23: a value of any type
  except null under a credential name becomes `[secret]` (FR-001).
- Rationale: keys are the tool's schema field names; values carry the model's free text (paths, names).

## R3 Flag meaning
- Decision: true when anything a replay serves changed (answer text, tool call inputs).
- Rationale: ReplayProvider serves `responseText` and `toolCalls` (audit.cpp:445-447) and reports the flag
  (audit.cpp:429); tests/qt/test_audit_replay.cpp:114 asserts it stays false for a redacted request whose answer
  replays byte-identically.
- Alternatives: also set it for request redaction (AC-3 read literally); rejected, a false warning on every such replay
  (analysis A1).

## R4 Request tool calls and results
- Decision: listed in the request text after their turn (Clarifications line form). The request hash is unchanged
  because `requestHash` hashes the request as sent (FR-005).
