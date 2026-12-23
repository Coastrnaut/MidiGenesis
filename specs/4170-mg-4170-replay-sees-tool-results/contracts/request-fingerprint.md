# Contract: request fingerprint versions (MG-4170)

- `requestHash(r)` = `requestHash(r, 1)`: unchanged values for all its users.
- `requestHash(r, 2)` equals `requestHash(r, 1)` when no turn has tool calls or tool results.
- Session audit records carry `request_hash_version`; RecordingProvider writes 2.
- `auditFromJson`: absent -> 1; not 1 or 2 -> `audit.format` "audit record <seq> has an unknown request_hash_version".
- `ReplayProvider::send`: compares in the record's version; on a difference `replay.diverged` "the request differs from
  record <seq> (request hash mismatch, fingerprint version <v>); replay stopped". The studio maps it to
  `studio.provider.replay_diverged` (exit 10), unchanged.
- docs/guides/privacy-security.md lists `request_hash_version` in the kAuditRecordFields row.
