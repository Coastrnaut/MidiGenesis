# Contract: kept audit transcript (MG-180 format 2, unchanged version)

Writer: `mg::ai::RecordingProvider` with recordTranscript = true. Readers: `auditFromJson`, `ReplayProvider`,
`studio audit export`, `studio provider ... replay:<audit>`.

- `tool_calls[*].input`: redacted JSON value (strings redacted at any depth).
- `request`: may now contain `tool_call` and `tool_result` lines (data-model.md).
- `redaction_altered`: true when redaction changed the answer text or a tool call input (what a replay serves).
- recordTranscript = false: no `transcript` object at all (unchanged).
