# Data model: MG-355 Portable transcript option

| Policy | Manifest `transcripts` | Snapshot content | Requested by |
|---|---|---|---|
| Excluded (default) | `excluded` | `provider_transcripts` and `transcript_settings` empty | everyone (studio always) |
| KeepProtected | `protected` | both tables exactly as stored (scheme, ciphertext, expiry, metadata) | API caller, explicitly |

No other value exists; there is no readable/plaintext policy.
