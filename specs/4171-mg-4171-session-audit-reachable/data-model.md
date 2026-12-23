# Data Model: MG-4171 part A

AuditTranscript (unchanged fields, `kAuditTranscriptFields`):
- request: "system: <redacted>\n" then per turn "<role>: <redacted text>\n", then for each tool call of the turn
  "  tool_call <name> <id>: <compact JSON of the redacted input>\n" and for each tool result
  "  tool_result <id>[ (error)]: <redacted content>\n".
- response_text: redacted answer text (unchanged rule).
- tool_calls: the answer's tool calls with every string value of `input` redacted and every value under a credential name
  replaced by `[secret]` (FR-001); id and name as received.
- redaction_altered: response text or any tool call input differs from what was received (what a replay serves).
