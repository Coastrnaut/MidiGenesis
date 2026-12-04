# MG-567 Archive portability test: research notes

Round 3 research note. One new source (S925) informs MG-567 and one earlier source is reused (S081); both are recorded
in docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S925 | SQLite: Single File Database | whole page | A database is one ordinary file whose format is portable across word sizes and byte orders; journal files exist only during transactions. | The archive's database snapshot opens unchanged elsewhere; what remains to prove is that nothing in it binds to the source machine (paths, keys, machine-bound ciphertext). | Copying the live workspace folder (rejected: journal side files and paths). | `test_fault_archive_portability` |
| S081 (reused) | Microsoft: CryptProtectData | Parameters; Remarks | DPAPI current-user ciphertext normally decrypts only for the same user on the same computer. | Song content must never depend on DPAPI; protected transcripts stay out of the archive and the imported song opens without any key. | Carry protected transcripts by default (rejected: unreadable elsewhere, MG-355 makes it an explicit option). | byte scan, 0 transcripts after import |

Decisions without an external source:

- The comparison is a single canonical JSON text (MG-356 persistence fingerprint, MG-390 history manifest, every version's
  canonical music) produced by the same Qt-free header in both processes; events are excluded because an import appends
  restore events.
- The importing helper links only the workspace storage adapter, so a successful open proves no cipher, credential store
  or provider code is needed for the song.

Limitations:

- No second computer or Windows account: a separate process with its own user-profile environment stands in; the real
  transfer is an owner-only check. DPAPI scope is the same Windows user in both processes, which is why independence is
  proven by absence (no ciphertext travels, no cipher linked) rather than by a failed decryption.
