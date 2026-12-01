# Data model: MG-489

| Entity | Field | Default | Maximum |
|---|---|---|---|
| IsolationLimits | maxTextBytes | 262144 | 4194304 |
| | maxToolCalls | 16 | 64 |
| | maxToolInputBytes | 65536 | 1048576 |
| | maxDepth | 32 | 64 |
| | maxStringBytes | 32768 | 1048576 |
| | maxArrayItems | 4096 | 65536 |
| | maxObjectMembers | 512 | 4096 |

Every field must be at least 1 and at most its maximum (`isolation.invalid_limits`).

Verdict codes (failure kind MalformedResponse, not retryable): `response.oversized`, `response.encoding`,
`response.injection`, `response.malformed_json`, `response.unexpected_tool`, `response.tool_input`.
