# Data Model: MG-1455
- **IngestIssue** (+ `bar`: optional int, >= 1).
- **DiagnosticLine**: `code`, `message` ("" for old records), `bar` (optional int, >= 1).
- **DiagnosticEntry**: `session`, `branch`, `task`, `taskKey`, `role`, `wholeSong`, `fromBar`, `toBar`, `providerProfile`, `model`, `mock`, `lines` (stored order, truncation line kept), `superseded`, `recordedAt`; `text()`.
- Stored payload issue object: `{"code", "path", "bar"?, "message"?}`.
- Error: `orch.inbox.quarantined` ("a failed result is never approved; ask the role again").
