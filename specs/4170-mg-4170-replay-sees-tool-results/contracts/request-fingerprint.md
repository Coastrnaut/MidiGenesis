# Contract: request fingerprint versions (MG-4170)

- `requestHash(r)` = `requestHash(r, 1)`: unchanged values for all its users.
- `requestHash(r, 2)` equals `requestHash(r, 1)` when no turn has tool calls or tool results.
- Session audit records carry `request_hash_version`; RecordingProvider writes 2.
- `auditFromJson`: absent -> 1; not 1 or 2 -> `audit.format` "audit record <seq> has an unknown request_hash_version".
- Session audit records also carry `request_hash_v1` (the version-1 value; empty in older audits).
- `ReplayProvider::send`: compares in the record's version; on a difference `replay.diverged`:
  - version-1 values equal: "the request differs from record <seq> only in a tool call or tool result (request hash
    mismatch, fingerprint version <v>; prompt and text match); a tool that returns a new id or revision on each run
    causes this; replay stopped"
  - otherwise: "the request differs from record <seq> in its prompt, text, model or offered tools (request hash
    mismatch, fingerprint version <v>); replay stopped"
  - when an answer served earlier in this replay has `redaction_altered`: the part before "; replay stopped" ends with "; an
    earlier answer was redacted when this session was recorded (private text such as a path or a password was replaced), so
    the replay sends the replaced text back and the request can differ even if the song is unchanged", in place of the
    clause about a new id or revision
  The studio maps it to
  `studio.provider.replay_diverged` (exit 10), unchanged.
- docs/guides/privacy-security.md lists `request_hash_version` and `request_hash_v1` in the kAuditRecordFields row.
