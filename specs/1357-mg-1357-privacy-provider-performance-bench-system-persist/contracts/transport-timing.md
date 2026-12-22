# Contract: transport timing in the session audit (MG-1357)

## Audit record (format 2, `midigenesis.session-audit`)

| field | type | written when |
|-------|------|--------------|
| `latency_ms` | integer | as before (MG-180, MG-1356) |
| `connect_ms` | integer >= 0 | the call reached the transport and a connection was ready (0 on a reused connection) |
| `first_byte_ms` | integer >= `connect_ms` | at least one response byte arrived |

Both new fields are optional (`kAuditRecordOptionalFields`). Records of refusals before the transport, mock, replay,
offline and CLI-backend calls, and every record read from an older audit, carry neither. `first_byte_ms <= latency_ms`.
Numbers only; no host, address, header or content is added. Not part of `request_hash`, `response_hash`, `schema_hash`
or the reproducibility manifest.

## CTest
`backlog.cap_0071.ac01_record_time_first_byte_separately` = `mg_qt_tests test_provider_transport_timing`. Cases:
`slowFirstByteClaude`, `slowFirstByteCompatible`, `slowStreamClaude`, `refusedHasNone`, `mockHasNone`,
`olderAuditRoundTrip`, `timeoutBeforeFirstByte`, `hashesUnchanged`, `plantTotalOnlyFails`.
The file is also picked up by the tests/qt glob as CTest `test_provider_transport_timing` (same as MG-1356's file).

No CLI command, MCP tool, schema literal or studio action is added (the audit format string is unchanged), so the
interface index is not regenerated.
