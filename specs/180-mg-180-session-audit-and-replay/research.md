# Research: MG-180 Session audit and replay

| Source | URL | Facts relied on (read 2026-11-30) |
|---|---|---|
| Microsoft Learn: CryptProtectData function (dpapi.h) | https://learn.microsoft.com/en-us/windows/win32/api/dpapi/nf-dpapi-cryptprotectdata | "Typically, only a user with the same logon credential as the user who encrypted the data can decrypt the data. In addition, the encryption and decryption usually must be done on the same computer" (roaming profiles are an exception). `CRYPTPROTECT_LOCAL_MACHINE` would let any user of the computer decrypt (not used). `CRYPTPROTECT_UI_FORBIDDEN` makes the call fail instead of showing UI. The output buffer is freed with `LocalFree`. The function "adds a Message Authentication Code (MAC) (keyed integrity check) to the encrypted data to guard against data tampering". Header `dpapi.h`, library `Crypt32.lib`. The prompt-struct flow is deprecated (not used: NULL prompt). |
| Anthropic API overview (S066) | https://platform.claude.com/docs/en/api/overview.md (verified for MG-168 the same day) | Every response carries a `request-id` header; stored in the audit after secret redaction. |
| Constitution II | `.specify/memory/constitution.md` | "Provider-generated output may vary and MUST be labeled as nondeterministic." |

## R1 What is recorded

- Decision: per exchange: provider id, kind, mock flag, model, request schema hash, tool names,
  request hash, response hash, stop reason, usage (reported flag), failure code, redacted request id;
  transcript (optional): redacted request text and response (text, tool calls, stop reason, usage).
- Rationale: enough to attribute calls and cost (T11) without content by default; transcript only
  when the user wants replay.

## R2 Hashes

- Decision: SHA-256 (existing `sha256Hex`) over `Json::dump()` of canonical objects:
  schema `{"output_schema":<schema|null>,"tools":[{"name","input_schema"}...]}`; request
  `{"max_tokens","model","schema_hash","system","turns":[{"role","text"}]}`; response
  `{"stop_reason","text","tool_calls":[{"id","input","name"}]}` (object keys sorted by the core JSON).
- Rationale: stable, reproducible, independent of transport formatting.

## R3 Replay

- Decision: outermost `RecordingProvider`; `ReplayProvider` verifies the incoming request hash and
  serves the stored redacted response; flags redaction-altered answers; mock-labeled.
- Rationale: the deterministic pipeline reproduces the score from identical provider answers
  (constitution II); re-sending to the provider would not (nondeterministic).

## R4 Storage

- Decision: `<id>.mgaudit`, header + JSON (plain, SHA-256 integrity line) or header + base64(DPAPI
  blob, current user, UI forbidden, no extra entropy); `QSaveFile`; retention by file age.
