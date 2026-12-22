# Data Model: MG-3053

- **CompileRecall** (request): `input` (exact text, 1..1048576 bytes), `source` (1..128 bytes, no control characters).
- **RecallRecord** (read back): `input`, `inputHash` (64 hex, SHA-256 of input), `source`, `eventDigest` (64 hex).
- **Payload key** `recall` of `revision.committed`: object with exactly `input`, `input_hash`, `source`,
  `event_digest`; present only on kind `mgl_compile`. Read rules: other keys, missing keys, non-string values, a hash
  that is not SHA-256 of `input`, or a non-compile kind -> damaged history (the service's existing mismatch error).
- **CompileRequest.sourceId**: optional; absent -> no recall (old route).
