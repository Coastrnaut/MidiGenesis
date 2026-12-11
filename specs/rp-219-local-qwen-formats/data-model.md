# Data model: Local Qwen and formats (RP-219)

- **Format**: MGL / ABC / JSON; prompt instruction; admission rule; released converter (name or none).
- **Cell**: id (Q1 MGL ordinary, Q2 MGL constrained, Q3 ABC ordinary, Q4 JSON ordinary); format; envelope.
- **Call**: cell, prompt id, seed (11 / 12), seed honoured (yes / no / unknown).
- **Log line**: binary sha256, model id, server address (loopback), settings, call, outcome (`admitted`,
  `rejected (stage)`, `refused`, `truncated`, `timeout`, `no_output`), realised note count, output tokens, wall time,
  time EST.
- **Log**: one per cell (Q1-Q4), sha256 recorded in the report.
- State: protocol draft → committed (sha) → logs appended → report filled.
