# Data Model: MG-3943

Read from `mg::ai::AuditRecord` (no new data):
- `effortSent`: "" (none) | off | low | medium | high | other
- `effortAccepted`: "" | honoured | ignored | unknown (the core verdict, MG-2596)
- `usage.reasoningReported` (bool), `usage.reasoningTokens` (int64)

Verdict line = "Reasoning setting: " + word + ". " + reasons, word = effortAccepted or "not audited" when empty.

| effortAccepted | effortSent | report | reasons |
|----------------|------------|--------|---------|
| "" | any | any | This call handed no reasoning setting to a local server. |
| honoured | off | 0 | Thinking was off and the local server reported 0 reasoning tokens. |
| ignored | off | N > 0 | Thinking was off, but the local server reported N reasoning tokens. |
| honoured | low/medium/high | N > 0 | Reasoning was <x> and the local server reported N reasoning tokens. |
| unknown | any | not reported | <Thinking was off / Reasoning was x>, and the local server did not report how many reasoning tokens it used. |
| unknown | low/medium/high/other | N | Reasoning was <x> and the local server reported N reasoning tokens, which does not show whether the setting was followed. |

| honoured or ignored | any | not reported | <Thinking was off / Reasoning was x>; the record does not say what the local server reported. |

No call yet: "Reasoning setting: not audited. No call has been made from this window yet."
