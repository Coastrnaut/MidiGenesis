# Implementation Plan: Provider calls record connection setup and time to first byte apart from total time (MG-1357)

**Branch**: `feat/spec-ahead-1` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1357-mg-1357-privacy-provider-performance-bench-system-persist/spec.md`

**Shared with**: MG-1356 (same files: include/midigenesis/ai/provider.h `StructuredResponse`, src/qt/claude.cpp,
src/qt/llm.cpp, src/ai/consent/audit.cpp; its `credentialReadMs` rule and `backlog.cap_0070.ac01` test stay as they are;
the new field names are `transportConnectMs`/`transportFirstByteMs`, JSON `connect_ms`/`first_byte_ms`). MG-1327 (same
"performance bench" area in the ledger; piano-roll bench in src/pianoroll; no common file, function or test name).

## Summary

`GuardedHttpResult` (include/midigenesis/qt/llm.h) gains `connectMs` and `firstByteMs` (`std::optional<qint64>`, unset
when not reached), measured with the same `QElapsedTimer` as `elapsedMs` in both transport paths of
`guardedPostJson` (src/qt/llm.cpp): on the QNetworkAccessManager path, connection ready = the first of `encrypted`
(HTTPS) or the first `uploadProgress` with sent > 0, first byte = `metaDataChanged`; on the plain loopback GET path
(`plainHttpGet`), connection ready = `QTcpSocket::connected`, first byte = the first `readyRead`. Both are clamped so
connect <= first byte <= elapsed. The Claude adapter (src/qt/claude.cpp, inside its `scrub` lambda once the request was
handed over) and the compatible adapter (src/qt/llm.cpp) copy them into two new `StructuredResponse` fields
`transportConnectMs`/`transportFirstByteMs` (`std::optional<std::int64_t>`). `RecordingProvider` (src/ai/consent/audit.cpp)
copies them into `AuditRecord` and `auditToJson` writes `connect_ms`/`first_byte_ms` only when set; `auditFromJson`
reads them when present. Both names join `kAuditRecordOptionalFields` (include/midigenesis/ai/audit.h) and the table in
docs/guides/privacy-security.md. A new Qt check sends through real chains to a mock server on 127.0.0.1 that holds its
first byte back (new `firstByteDelayMs` in tests/support/mock_http_server.h).

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (`ai` provider and audit types; Qt-free: plain optional integers), mg_qtsupport
(transport, adapters, provider factory), QtTest, tests/support/mock_http_server.h

**Storage**: session audit JSON gains two optional numeric fields; format version stays 2

**Testing**: QtTest file `tests/qt/test_provider_transport_timing.cpp` (picked up by the tests/qt glob), registered in
tests/qt/CMakeLists.txt beside `backlog.cap_0070.ac01_*`: `backlog.cap_0071.ac01_record_time_first_byte_separately`,
`TIMEOUT 300`, the Qt ENVIRONMENT line of its neighbours plus `MG_NO_LIVE_CALLS=1`

**Target Platform**: Windows x64 (record), Linux, macOS

**Project Type**: desktop application and Qt-free core library

**Performance Goals**: none (measurement only)

**Constraints**: mg_core Qt-free; no network beyond 127.0.0.1 in the check; no new send, retry or resend; hashes and the
MG-106 manifest unchanged; records without the fields byte-identical to before

**Scale/Scope**: 2 headers (llm.h, provider.h) + audit.h, 3 sources, 1 test-support field, 1 new test file, 1 CTest row,
1 doc table row

## Constitution Check

- II Local-first, offline, deterministic core: plain fields in core, no Qt, no network. PASS
- III Safe optional integrations: timers only; no new send, retry, fallback or switch. PASS
- V Proportionate verification: one targeted check with a planted total-only route. PASS
- VI Honest measurement: total, set-up and first byte measured on one clock and kept apart. PASS
- VII Privacy: numbers only, no host or content added; fake keys; nothing leaves 127.0.0.1. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1357-mg-1357-privacy-provider-performance-bench-system-persist/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/transport-timing.md
├── checklists/requirements.md, checklists/timing.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/qt/llm.h          # GuardedHttpResult::connectMs, firstByteMs
src/qt/llm.cpp                        # measure in guardedPostJson (QNAM path) and plainHttpGet; compatible adapter copies
src/qt/claude.cpp                     # Claude adapter copies them after hand-over
include/midigenesis/ai/provider.h     # StructuredResponse::transportConnectMs, transportFirstByteMs
include/midigenesis/ai/audit.h        # AuditRecord::connectMs, firstByteMs; kAuditRecordOptionalFields += 2 names
src/ai/consent/audit.cpp              # RecordingProvider copies; auditToJson/auditFromJson write/read when set
docs/guides/privacy-security.md       # optional-fields table row
tests/support/mock_http_server.h      # firstByteDelayMs (default 0: existing tests unchanged)
tests/qt/test_provider_transport_timing.cpp  # new check
tests/qt/CMakeLists.txt               # registration
```

**Structure Decision**: existing modules; one new test file.

**GUI / CLI**: showing the figures in the studio audit view (GUI split) or in the per-call cost summary (new id) is not
planned here.

## Complexity Tracking

None.
