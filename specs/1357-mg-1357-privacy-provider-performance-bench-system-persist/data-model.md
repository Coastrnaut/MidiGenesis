# Data Model: MG-1357

## GuardedHttpResult (include/midigenesis/qt/llm.h, additions)
- `std::optional<qint64> connectMs`: ms from transport start to connection ready; unset when never connected.
- `std::optional<qint64> firstByteMs`: ms from transport start to the first response byte; unset when none arrived.
- Rule: when set, 0 <= connectMs <= firstByteMs <= elapsedMs.

## StructuredResponse (include/midigenesis/ai/provider.h, additions)
- `std::optional<std::int64_t> transportConnectMs`, `transportFirstByteMs`: copied from the transport result of the
  attempt whose answer is returned; unset for mock, replay, offline, CLI backend and refusals before the transport.
  Not serialised to a provider, not hashed.

## AuditRecord (include/midigenesis/ai/audit.h, additions)
- `std::optional<std::int64_t> connectMs`, `firstByteMs`; JSON `connect_ms`, `first_byte_ms`, written only when set,
  read only when numbers. Listed in `kAuditRecordOptionalFields`. Format version 2 unchanged.

## MockHttpServer (tests/support/mock_http_server.h, addition)
- `int firstByteDelayMs = 0`: wait this long after a complete request before writing any byte of the reply.
