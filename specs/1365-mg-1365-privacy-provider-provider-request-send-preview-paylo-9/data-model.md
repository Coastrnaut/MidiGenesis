# Data Model: MG-1365

- Proxy: no new field or settings key (spec FR-001; a per-provider option is parked for the owner).
- `PreparedSend.localShare` { int explicitFields; int totalFields; int sentenceChars; } (optional).
- `mg.local_share/1` line: {schema, run, step:"brief", explicit_fields, total_fields, sentence_chars, share (explicit/total, 3 decimals)}. No words.
- Role task params: `output_budget` (0 or 1..65536), `min_tool_tokens` (1..65536, default 128).
