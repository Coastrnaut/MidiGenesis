# Contract: transcript vault (MG-491)

`include/midigenesis/workspace/transcripts.h` (Qt-free) and `include/midigenesis/qt/transcript_cipher.h`.

| Operation | Effect | Errors |
|---|---|---|
| `TranscriptVault::settings()` | `{enabled=false, retentionDays=0}` when never configured | ws.store.* |
| `configure(enabled, retentionDays)` | stores the settings; does not delete or re-date existing transcripts | ws.transcript.retention (1..365 when enabled) |
| `save(auditSeq, TranscriptText, cipher)` | re-redaction check, protect, store with expiry = now + retention | ws.transcript.disabled, ws.transcript.unredacted, ws.transcript.too_large, ws.transcript.audit, ws.transcript.exists, ws.transcript.encrypt, ws.store.* |
| `open(seq, cipher)` | verify SHA-256, unprotect, check magic + JSON | ws.transcript.missing, ws.transcript.integrity, ws.transcript.decrypt, ws.transcript.format |
| `list()` | metadata only; never calls the cipher | ws.store.* |
| `remove(seq)`, `removeAll()`, `purgeExpired(now)` | zero ciphertext, delete row(s); audit rows untouched | ws.transcript.missing |

`TranscriptCipher`: `scheme()`, `protect(plain) -> Result<bytes>`, `unprotect(bytes) -> Result<plain>`.
`DpapiTranscriptCipher(entropy = default application entropy)`: scheme `dpapi-user-v1`; errors
`transcript.encrypt_failed` / `transcript.decrypt_failed`; non-Windows builds always fail (no fallback).
