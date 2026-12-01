# Research: MG-355 Portable transcript option

Sources (read-only page fetches on 2026-12-01; paraphrased). Reused: S454 (CryptProtectData). New: S774.

- **S454** Microsoft Learn, CryptProtectData, Remarks (re-read 2026-12-01): typically only a user with matching logon
  credentials can decrypt, usually only on the computer where the data was encrypted (roaming profiles are an
  exception); a MAC guards against tampering.
- **S774** NIST SP 800-132 (2010), Recommendation for Password-Based Key Derivation, Part 1: Storage Applications,
  abstract: methods for deriving master keys from passwords or passphrases to protect stored data or the keys that
  protect it (salt and iteration count are its parameters; read at abstract level).

## Decisions

- **Decision**: default `excluded`; explicit `protected` keeps DPAPI ciphertext as-is. **Rationale**: S454 - the
  ciphertext is bound to the account (and usually the computer), so it is useless elsewhere but harmless; songs must
  never depend on it.
- **Decision**: no decrypt or re-encrypt on export. **Rationale**: section 5 "no plaintext fallback"; MG-491 has no
  plaintext path.
- **Decision**: portable encryption deferred. **Rationale**: a passphrase scheme (S774-style key derivation plus
  authenticated encryption) needs owner approval, key-handling UX and recovery decisions; it is recorded as a design
  with criteria, not implemented. **Alternatives**: DPAPI with CRYPTPROTECT_LOCAL_MACHINE (still machine-bound),
  shipping a key with the archive (no protection).
