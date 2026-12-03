# MG-491 Optional encrypted transcripts: research notes

Round 3 research note. Sources are registered in docs/lab/engineering/research/sources.json and source-register.md (S454 reused,
S533, S534). Each was read live on 2026-11-30 as a read-only page fetch. Claims are paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S454 | Microsoft, CryptProtectData | Remarks | Without the local-machine flag, data is protected for the current user and normally decrypts only for the same user on the same computer. | Current-user DPAPI binds transcripts to the person who saved them, with no key management in MidiGenesis. | LOCAL_MACHINE scope (rejected: any local user could decrypt). Own key in Credential Manager (rejected: more to manage, no gain). | `test_transcript_dpapi` round trip. |
| S533 | Microsoft, CryptUnprotectData | Parameters, Remarks | The same optional entropy must be supplied to decrypt. Failure returns FALSE. Tampering is detected with varying errors, and corrupted output can occasionally decrypt, so an application integrity check is advised. | An application entropy, a stored ciphertext SHA-256 checked before decrypting, and a magic header with valid JSON after it make every wrong or damaged blob a clean refusal. | DPAPI's own MAC only (rejected per the remark). | Other-entropy, foreign-blob and corrupted-blob cases; vault scheme, integrity and format checks. |
| S534 | SQLite, PRAGMA secure_delete | secure_delete | With secure_delete on, deleted content is overwritten with zeros. It is normally off, which leaves forensic traces. | With secure_delete on, plus an explicit overwrite, a deleted transcript's ciphertext disappears from the closed database file. | VACUUM after each delete (rejected: rewrites the file). FAST mode (rejected: freelist traces). | `vaultOnWorkspaceFile`: the ciphertext slice is absent after delete and close. |

Limitations: automated tests cannot log on as a second Windows user. "Cannot decrypt under a different user" is shown
with a different entropy, a foreign blob and a corrupted blob. A real second-account check is owner-only and is not
claimed. Not-yet-checkpointed WAL frames, backups and exports may hold older copies. DPAPI ciphertext does not move
with the project to another user or computer. The existing MG-179 transcript files and MG-180 audit files are
unchanged by this feature.
