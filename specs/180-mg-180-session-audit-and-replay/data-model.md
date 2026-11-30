# Data model: MG-180 Session audit and replay

## AuditRecord

| Field | Type | Rule |
|---|---|---|
| seq | int | 1-based |
| provider, providerKind, model | string | provider-reported model when present |
| mock | bool | true for mock and replay providers |
| schemaHash, requestHash | 64 hex | always |
| responseHash | 64 hex or "" | "" for failures |
| tools | string[] | tool names offered |
| stopReason, failureCode, requestId | string | requestId secret-redacted |
| usage | input, output, cacheCreation, cacheRead, reasoning, reported | |
| transcript (optional) | request (redacted text), responseText, toolCalls, stopReason, redactionAltered | only when transcripts enabled |

## SessionAudit

`version` (1), `sessionId` ([A-Za-z0-9_-]{1,64}), `appVersion`, `createdUtc`, `nondeterminism`
(note), `transcriptIncluded`, `records` (max 1 000), `overflow` (records not stored),
`acceptedScoreHash` ("" until accepted).

## Audit file

```text
MGAUDIT1 plain <sha256 of JSON>\n<JSON>
MGAUDIT1 dpapi\n<base64 of CryptProtectData(JSON)>
```
