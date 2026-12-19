# Data model: MG-1308

- **Protected archive**: manifest transcripts = "protected"; carries ciphertext only.
- **Locked transcript**: (seq, auditSeq, createdAt, expiresAt, ciphertext); opened only by the original key.
- **Sealed state snapshot** (test): ciphertext bytes, transcript list rows, MIDI bytes of main. Equal before/after.
