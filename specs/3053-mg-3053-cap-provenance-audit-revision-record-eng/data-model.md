# Data Model: MG-3053

- **CompileRecall** (request): `input` (exact text, 1..1048576 bytes), `source` (1..128 bytes, no control characters).
- **RecallRecord** (read back): `input` (the text read from its blob), `inputHash` (the blob's content hash, which
  every verified read checks), `source`, `eventDigest` (64 hex).
- **Input blob**: kind `draft`, written in the commit transaction (an event payload is capped at 16 KiB, the input
  may be 1 MiB).
- **Payload key** `recall` of `revision.committed`: object with exactly `input` (the blob's content hash), `source`,
  `event_digest`; present only on kind `mgl_compile`. Read rules: other keys, missing keys, non-string values, a blob
  that is missing or whose bytes no longer match its hash, or a non-compile kind -> damaged history (the service's
  existing mismatch error, `ws.service.metadata`).
- **CompileRequest.sourceId**: optional; absent -> no recall (old route).
