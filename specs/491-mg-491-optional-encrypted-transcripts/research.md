# Research: MG-491 Optional encrypted transcripts

## R1 DPAPI current-user protection

- Decision: CryptProtectData without CRYPTPROTECT_LOCAL_MACHINE (current user), with an application entropy blob and
  CRYPTPROTECT_UI_FORBIDDEN; CryptUnprotectData with the same entropy. S454: by default only a user with the same logon
  credentials can decrypt, normally on the same computer. S533: the same optional entropy must be supplied on
  decryption; failure returns FALSE.
- Integrity: S533 warns that tampering may be detected with varying errors and in some cases decryption may succeed
  with corrupted output, and advises an application-level check. Decision: store the ciphertext SHA-256 and verify it
  before decrypting; the plaintext carries a magic header and must parse as the expected JSON.
- Alternatives: DPAPI-NG or own AES key in Credential Manager (rejected: more key management, no benefit for a single
  local user); LOCAL_MACHINE scope (rejected: any local user could decrypt).

## R2 Different user cannot decrypt

- Decision: automated tests use a different entropy (a different protection context), a blob protected under another
  context, and corrupted ciphertext; all must fail. A real second Windows account is an owner-only check.

## R3 Deletion

- Decision: enable `PRAGMA secure_delete = ON` on every adapter connection (S534: deleted content is overwritten with
  zeros; otherwise forensic traces remain), and overwrite the ciphertext with zeros before deleting the row.
- Limits: content in not-yet-checkpointed WAL frames, backups and exports may keep older copies (MG-492 states it).

## R4 Never plaintext

- Decision: the vault calls protect() before any write and writes nothing if it fails; there is no code path that
  stores the plain text; the core has no cipher of its own.

Sources: S454 (CryptProtectData, reused), S533 (CryptUnprotectData), S534 (SQLite PRAGMA secure_delete).
