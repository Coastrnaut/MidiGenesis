# Research: MG-1357

## R1 Where "connection ready" and "first byte" are observable
- Decision: QNetworkAccessManager path of `guardedPostJson` (src/qt/llm.cpp): `QNetworkReply::encrypted` (HTTPS, TLS
  finished) or the first `uploadProgress` with sent > 0 (the connection accepted request bytes), whichever comes first,
  is "connection ready"; `QNetworkReply::metaDataChanged` (status and headers parsed) is "first byte". Plain loopback GET
  path (`plainHttpGet`): `QTcpSocket::connected` and the first `readyRead`.
- Rationale: these signals exist in every supported Qt 6 release and are already in use beside the ones we add
  (`uploadProgress` for RP-179). Newer signals (`socketStartedConnecting`, `requestSent`) would tie the feature to a
  minor version.
- Alternatives: QNetworkReply timing attributes (not provided by Qt); a raw socket for HTTPS (loses MG-170 TLS config;
  rejected).
- Note: a POST without a body cannot occur for providers (RP-179 one-shot body is always non-empty); a GET over HTTPS
  (model listing) gets its "connection ready" from `encrypted`; a GET over plain HTTP uses `plainHttpGet`.

## R2 Clock and clamping
- Decision: the existing `QElapsedTimer timer` started right before the request is issued; `connectMs` and
  `firstByteMs` are `timer.elapsed()` at the signal; after the loop, `firstByteMs = min(firstByteMs, elapsedMs)` and
  `connectMs = min(connectMs, firstByteMs)` when both are set.
- Rationale: one clock gives FR-005 by construction; the key lookup (MG-1356) happens before the transport and is never
  inside it.

## R3 Carrying the figures to the audit
- Decision: `StructuredResponse::transportConnectMs` / `transportFirstByteMs` (`std::optional<std::int64_t>`), set by the
  adapters from the transport result on every result returned after `guardedPostJson` (Claude: in `scrub` when
  `handedOver`; compatible: right after `guardedPostJson` like `last_.elapsedMs`). `RecordingProvider::send` copies
  them into `AuditRecord::connectMs` / `firstByteMs`.
- Rationale: the same route MG-1356 used for `credentialReadMs`. Decorators (account failover, budget retry) return the
  last attempt's response object, so its figures pass through unchanged (spec: last attempt).
- Alternatives: a side channel from the transport to the audit (couples Qt transport to core audit; rejected).

## R4 Persistence and compatibility
- Decision: `auditToJson` writes `connect_ms` / `first_byte_ms` only when set; `auditFromJson` reads them only when they
  are numbers. Both names go to `kAuditRecordOptionalFields`; docs/guides/privacy-security.md's optional-fields row lists
  them (kept equal by `mg_repo_check audit-fields`, CTest docs.audit_fields; core.provider_ops checks written fields
  against the lists). Format version stays 2. `requestHash`, `responseHash` and `schemaHash` do not read them.
- Rationale: older audits round-trip byte-identically; readers ignoring unknown keys keep working.

## R5 Planted delays and the plant
- Decision: `MockHttpServer::firstByteDelayMs` (default 0) delays the whole reply after a complete request; for the
  streamed case the existing `chunks` + `chunkIntervalMs` stream a fast first chunk then the rest over 400 ms. The
  planted total-only route is a test decorator that strips both fields from the response before the audit wrapper sees
  it; the check must then fail with "connect_ms missing".
- Rationale: deterministic delays on 127.0.0.1 only; the plant reproduces the ledger's failure mode ("only total wall
  time logged").
