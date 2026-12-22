# Data Model: MG-1365

- `AllowlistEntry.useSystemProxy` (bool, default false; settings key `use_system_proxy` written only when true).
- `PolicyDecision.useSystemProxy`, `GuardedHttpResult.viaSystemProxy`, `StructuredResponse.viaSystemProxy` (bool).
- `AuditRecord.viaSystemProxy` -> JSON `via_system_proxy`, written only when true.
- `PreparedSend.localShare` { int explicitFields; int totalFields; int sentenceChars; } (optional).
- `mg.local_share/1` line: {schema, run, step:"brief", explicit_fields, total_fields, sentence_chars, share (explicit/total, 3 decimals)}. No words.
- Role task params: `output_budget` (0 or 1..65536), `min_tool_tokens` (1..65536, default 128).
