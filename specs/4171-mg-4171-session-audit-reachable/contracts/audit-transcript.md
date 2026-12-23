# Contract: kept audit transcript (MG-180 format 2, unchanged version)

Writer: `mg::ai::RecordingProvider` with recordTranscript = true. Readers: `auditFromJson`, `ReplayProvider`,
`studio audit export`, `studio provider ... replay:<audit>`.

- `tool_calls[*].input`: `redactJson(input, policy)` (privacy.h), the same value `sanitizeRequest` sends for that input:
  strings redacted at any depth, `[secret]` for any value except null under a credential name.
- `request`: may now contain `tool_call` and `tool_result` lines (data-model.md); a `tool_call` line holds the same
  redacted input.
- `redaction_altered`: true when redaction changed the answer text or a tool call input (what a replay serves).
- recordTranscript = false: no `transcript` object at all (unchanged).
