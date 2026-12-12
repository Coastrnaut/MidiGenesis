# CX012-0251: can Qt silently resend a provider POST? (engineering check)

Source row: CX012-0251 in `docs/lab/idea-inventory/merged/none-b-review/read-method-proposals.tsv` (branch review/discovery).
Checked: static reading of origin/main 9db312397 (src/qt/llm.cpp, include/midigenesis/qt/llm.h and
tests/qt/test_qnam_no_resend.cpp are identical on review/discovery). No build, no run, no provider contacted.

## Verdict: not a gap

The claim is right about Qt and wrong about the code. Qt's HTTP/1.1 channel does resend a request by itself
(any method, POST included) when the connection drops while it writes the request or waits for the reply. It also
resends after an authentication challenge it can answer. No QNetworkRequest attribute turns this off. MidiGenesis
already blocks it for every provider POST with a one-shot upload device. This landed as RP-179 (C12-R3), commit
185e8261b of 2026-12-05, and is on main. MG-1079 is the wrong place to look for it: MG-1079 is the budget-level
no-resend rule (reservations, the uncertain state and resume in `src/ai/budget.cpp` and the real_validation paid
route; spec FR-007 and SC-002). The transport-level guard belongs to RP-179.

## Evidence (file:line on 9db312397)

- `src/qt/llm.cpp:51-62`: the design note. It names Qt's resend path (`QHttpNetworkConnectionChannel::_q_error`,
  `RemoteHostClosedError`, up to 3 reconnects, no method check, the 401/407 resend). It also names the rewind every
  resend needs: `resetUploadData` -> `QNetworkReplyHttpImpl::resetUploadDataSlot` ->
  `QNonContiguousByteDeviceIoDeviceImpl::reset` -> `QIODevice::reset()`. If the rewind fails, Qt finishes the reply
  with `QNetworkReply::ContentReSendError` instead of resending.
- `src/qt/llm.cpp:63-86` `OneShotBody`: a plain QIODevice, not a QBuffer. Once any byte has been read, `reset()`
  returns false and `seek()` refuses to go backward. Because `isSequential()` is false and `size()` is known, QNAM does
  not keep its own buffered copy that it could rewind instead.
- `src/qt/llm.cpp:323-327`: every POST through `guardedPostJson` uses `newOneShotUploadBody(r.body)`. It never uses
  `nam.post(req, QByteArray)`. Qt would wrap that QByteArray in a resettable QBuffer or byte-array device, which is
  the resettable case the claim worries about.
- `src/qt/llm.cpp:360-363, 378`: `uploadComplete` comes from uploadProgress(sent == total), and `resendRefused` comes
  from `ContentReSendError`.
- `src/qt/llm.cpp:401-404` `transportFailure`: a network error with status 0 after a full upload or a refused resend
  becomes `FailureKind::Network`, code `net.uncertain_delivery`. That means recorded as sent, charged at worst case,
  never resent automatically, and no switch of provider (MG-832 unknown-outcome path).
- Only one QNetworkAccessManager exists in src/: `src/qt/llm.cpp:302`. Every adapter (claude.cpp,
  claude_connect_service.cpp, localserver.cpp, local_detect.cpp) goes through `guardedPostJson`. The only other match,
  in tools/repo_check, is architecture and threat-model checks that do not use the network.
- Plain-http GETs (local model listing and detection) skip QNAM. `src/qt/llm.cpp:189-272` `plainHttpGet` makes one
  QTcpSocket attempt with `Connection: close` and no retry (MAC-TEST-038). HTTPS GETs still use QNAM and can be
  resent by Qt. They are model listings only: idempotent, never billed, and not a POST.

## Tests that already prove it (tests/qt/test_qnam_no_resend.cpp, ctest `test_qnam_no_resend`)

- `closeAfterBodyIsNotResent` (rows graceful-close, abort, late-close and late-abort; lines 145-172): a 127.0.0.1 fake
  server reads the whole body and then drops the connection. The test asserts exactly 1 POST line on any connection,
  status 0, `uploadComplete`, `net.uncertain_delivery`, `!failedBeforeSending` and `!isAutoResendable`. This is the
  test the review row asks for.
- `dropWhileWritingIsNotResent` (174-190): an 8 MiB body, with the drop after 64 KiB. The test asserts 1 POST line.
- `providerReportsUncertainOutcome` and `claudeReportsUncertainOutcome`: the uncertain code reaches the
  compatible-provider and Claude adapters.
- `qtResendIsRefusedByOneShotBody` (286-350): the control case. A plain QBuffer under a 401 challenge makes Qt send
  the POST twice, so the test does detect a resend. The one-shot body arrives once and the reply ends with
  ContentReSendError.
- Qt versions: CI uses Qt 6.8.3 (`.github/workflows/linux-ci.yml:119,270`, `macos-ci.yml:60`, and windows-ci). The
  local build uses 6.11.1. The llm.cpp note records the check against both.

## Answers to the four questions

1. Does Qt resend the POST body on this code path? No. The upload is a non-resettable `OneShotBody`, not a QByteArray.
   Before the first body byte is read, `reset()` still succeeds (`!started_`). A reconnect at that point can repeat
   only the request headers, and the server never received a body to act on. This is deliberate and harmless.
2. Attributes: none is set, and none is needed. `DoNotBufferUploadDataAttribute` would not stop a rewind of the
   caller's own device. Qt has no "no resend" attribute. `Connection: close` would not stop the reconnect-and-resend
   path either. Blocking the rewind is the only reliable lever, and the code uses it.
3. Is the risk real?
   - LM Studio loopback (http, HTTP/1.1): the risk is real in Qt, but closed in the code. The fake-server tests use
     exactly this transport.
   - Claude HTTPS: Qt 6 allows HTTP/2 by default (`Http2AllowedAttribute` defaults to true, negotiated by ALPN), so
     Claude calls probably run over HTTP/2. Any HTTP/2 resend in Qt must also read the body again from the same upload
     byte device, so `OneShotBody` blocks it the same way. Streams that the server's GOAWAY marks as not processed
     were never processed by the server, so a double charge cannot happen there. Over HTTP/1.1 fallback, the tested
     guard applies directly.
4. MG-1079's guard covers the budget layer only: the reservation, uncertain recovery, `real.uncertain` on resume, and a
   retry only through `resolve` with acknowledgement (spec.md User Story 3, FR-003, FR-007, SC-002). It does not touch
   src/qt/llm.cpp, and it does not need to.

## Residual (optional, not a gap)

There is no automated test of the HTTPS/HTTP/2 path. All the no-resend tests use plain-http HTTP/1.1 on loopback. The
HTTP/2 conclusion rests on reading the code: every Qt resend has to rewind the upload device. A possible later chore
(DRAFT, not required) is a parameterized row of `closeAfterBodyIsNotResent` with
`QNetworkRequest::Http2DirectAttribute` (h2c prior knowledge) against a minimal test-only HTTP/2 loopback server that
sends GOAWAY or RST_STREAM after reading the body. It would assert one HEADERS frame and `net.uncertain_delivery`. The
cost is a hand-rolled HTTP/2 framer in a test. Suggested placement: backlog, not before the next release candidate.
