# Contract: kept audit transcript (MG-180 format 2, unchanged version)

Writer: `mg::ai::RecordingProvider` with recordTranscript = true. Readers: `auditFromJson`, `ReplayProvider`,
`studio audit export`, `studio provider ... replay:<audit>`.

- `tool_calls[*].input`: redacted JSON value (strings redacted at any depth).
- `request`: may now contain `tool_call` and `tool_result` lines (data-model.md).
- `redaction_altered`: true when anything kept was changed by redaction.
- recordTranscript = false: no `transcript` object at all (unchanged).
