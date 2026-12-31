# Tasks: Provider calls record connection setup and time to first byte apart from total time (MG-1357)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/transport-timing.md

**Test regex (targeted run)**: `^(backlog\.cap_0071\.ac01_record_time_first_byte_separately|backlog\.cap_0070\.ac01_start_latency_timer_after_credential|core\.provider_ops|docs\.audit_fields(_selftest)?|docs\.guide_audit_facts.*|test_provider_transport_timing|test_provider_latency|test_claude_batch_route|governance\.(interface_index|r6_test_honesty))$`

**Shared with**: MG-1356 (same files; its `credentialReadMs` and test unchanged), MG-1327 (same ledger area, no common file).

## Phase 1: Setup

- [ ] T001 Write RESUME.md (stage, open tasks) in specs/1357-mg-1357-privacy-provider-performance-bench-system-persist/RESUME.md Waived by amendments/001.md (ruling 573).

## Phase 2: Foundational

- [X] T002 Add `std::optional<qint64> connectMs, firstByteMs` to `GuardedHttpResult` in include/midigenesis/qt/llm.h with the comment "ms from transport start; unset when not reached; 0 <= connectMs <= firstByteMs <= elapsedMs"
- [X] T003 Add `std::optional<std::int64_t> transportConnectMs, transportFirstByteMs` to `StructuredResponse` in include/midigenesis/ai/provider.h (comment: copied from the transport of the attempt whose answer is returned; never serialised to a provider, hashed or shown as model text)
- [X] T004 Add `std::optional<std::int64_t> connectMs, firstByteMs` to `AuditRecord` and `"connect_ms", "first_byte_ms"` to `kAuditRecordOptionalFields` in include/midigenesis/ai/audit.h (format version stays 2)
- [X] T005 Add `int firstByteDelayMs = 0;` to `MockHttpServer` in tests/support/mock_http_server.h: after a complete request, wait that long (QTimer, single shot) before writing any byte of the reply; 0 keeps every existing test unchanged

## Phase 3: User Story 1 - a slow first byte is told apart from a slow connection (P1)

**Independent test**: cases `slowFirstByteClaude`, `slowFirstByteCompatible`, `slowStreamClaude`, `plantTotalOnlyFails`

- [X] T006 [US1] In src/qt/llm.cpp `guardedPostJson` (QNetworkAccessManager path): set `out.connectMs = timer.elapsed()` on the first of `QNetworkReply::encrypted` or `uploadProgress` with sent > 0, `out.firstByteMs = timer.elapsed()` on the first `metaDataChanged`; after the loop clamp `firstByteMs <= elapsedMs` and `connectMs <= firstByteMs`
- [X] T007 [US1] In src/qt/llm.cpp `plainHttpGet`: `connectMs` on `QTcpSocket::connected`, `firstByteMs` on the first `readyRead`; same clamping
- [X] T008 [US1] In src/qt/claude.cpp, inside `scrub` when `handedOver` is true, copy `res.connectMs`/`res.firstByteMs` into `transportConnectMs`/`transportFirstByteMs` (capture the transport result after `guardedPostJson`); same in the compatible adapter in src/qt/llm.cpp next to `last_.elapsedMs = res.elapsedMs`
- [X] T009 [US1] In src/ai/consent/audit.cpp `RecordingProvider::send`: `rec.connectMs = r.transportConnectMs; rec.firstByteMs = r.transportFirstByteMs;`; `auditToJson` writes `connect_ms`/`first_byte_ms` only when set; `auditFromJson` reads them only when they are numbers; `requestHash`, `responseHash`, `requestSchemaHash` untouched
- [x] T010 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_provider_transport_timing no. 1545 Passed: refusedAndMockHaveNone, olderAuditRoundTrip, timeoutBeforeFirstByte, hashesUnchanged) Create tests/qt/test_provider_transport_timing.cpp (QtTest; fake keys; chains from the provider factory, as tests/qt/test_provider_latency.cpp): `slowFirstByteClaude` and `slowFirstByteCompatible` (firstByteDelayMs 400 → connect_ms < 400, first_byte_ms >= 400, latency_ms >= first_byte_ms in the audit JSON); `slowStreamClaude` (chunks with chunkIntervalMs so the stream lasts >= 400 ms → first_byte_ms < 400, latency_ms >= 400); `plantTotalOnlyFails` (a test decorator that clears both response fields before the audit wrapper; the helper that checks a record must report "connect_ms missing" for it)

## Phase 4: User Story 2 - records without a network call stay as they were (P2)

**Independent test**: cases `refusedHasNone`, `mockHasNone`, `olderAuditRoundTrip`, `timeoutBeforeFirstByte`

- [x] T011 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_provider_transport_timing no. 1545 Passed) In tests/qt/test_provider_transport_timing.cpp: `refusedHasNone` (no consent, and a policy refusal of https://203.0.113.1, both refused before any connection → neither field); `mockHasNone` (mock provider → neither field); `olderAuditRoundTrip` (tests/fixtures/r6/e13/mock-session-audit.json read and written again → identical bytes); `timeoutBeforeFirstByte` (`silent` mock server with a short timeout → connect_ms present, first_byte_ms absent); `hashesUnchanged` (the same planted call with and without the two fields stripped gives equal `request_hash`, `response_hash` and `schema_hash`, FR-009)

## Phase 5: Polish & Cross-Cutting

- [X] T012 Add `connect_ms`, `first_byte_ms` with one sentence each to the `kAuditRecordOptionalFields` row of docs/guides/privacy-security.md; run `docs.audit_fields` and `docs.guide_audit_facts*`
- [X] T013 Register in tests/qt/CMakeLists.txt beside `backlog.cap_0070.ac01_*`: `add_test(NAME backlog.cap_0071.ac01_record_time_first_byte_separately COMMAND mg_qt_tests test_provider_transport_timing)` with `TIMEOUT 300` and the neighbours' ENVIRONMENT line plus `;MG_NO_LIVE_CALLS=1`; re-run `cmake --preset windows-msvc-ninja`
- [X] T014 Update tests/core_standalone/provider_ops_check.cpp only if it lists optional fields by hand (it reads `kAuditRecordOptionalFields`); run `core.provider_ops`
- [x] T015 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 877 and 4629 Passed) Confirm no interface-index change (no CLI, MCP, schema literal or studio action) with the interface index in `-DMODE=check` ("0 defects"); if the new QtTest is not covered by the existing honesty rules, add a reviewed entry to tests/r6/end_user_paths/honesty-reasons.json
- [x] T016 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.cap_0071.ac01 no. 2225 and no. 1545 Passed; the record is that report) Build through the build token and run the regex above through the test token; record results in RESUME.md

## Dependencies

T002..T005 → T006, T007 (llm.cpp) → T008 (claude.cpp, llm.cpp) → T009 (audit.cpp) → T010 → T011 → T012..T016.
T003/T004 [P] with each other (different headers) but listed sequentially for clarity; T012 [P] with T013.

## Implementation strategy

MVP is US1 (fields measured, carried and persisted, with the plant); US2 proves compatibility and is required before
the gate.

## Phase 6: Convergence

- [x] T017 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: the test's line 238; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 1545 Passed) Add the case `plantTotalOnlyFails` (a decorator that clears both response fields before the audit wrapper) to tests/qt/test_provider_transport_timing.cpp, per FR-008 and SC-004 (partial)
- [x] T018 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: the test's line 224; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 1545 Passed) Add the policy-refusal case (https://203.0.113.1, 0 connections, neither field), per FR-004 (partial)
- [x] T019 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: the test's lines 279-298; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 1545 Passed) Compare the hashes of two real calls in `hashesUnchanged`, one with the two fields stripped before the audit wrapper, so that the test can fail, per FR-009 (partial)
- [x] T020 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: spec.md FR-004, lines 112-113) Record in the spec that the older-audit check compares the second pass with the first, not with the file, and why, per FR-004 and SC-003 (partial)
