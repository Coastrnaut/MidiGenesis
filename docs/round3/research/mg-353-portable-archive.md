# MG-353 Portable archive: research notes

One new source (S771) and one registered source (S700) inform MG-353.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S771 | PKWARE APPNOTE.TXT 6.3.10 | 4.3.6, 4.3.7, 4.3.12, 4.3.16, 4.4.2, 4.4.4, 4.4.5, 4.4.7, 4.4.15, 4.4.17.1 | Local headers and data, then a central directory and an end record; flag bits for encryption, data descriptors and UTF-8; method 0 = stored; CRC-32 of the data; names relative with forward slashes. | A strict stored-only subset reads back bit-exact and lets the reader refuse anything else before extraction. | Qt private zip classes; a vendored compression library; a custom format. | `core.workspace_archive_standalone`, `test_workspace_archive` |
| S700 | SQLite documentation, VACUUM | 2.1 VACUUM with an INTO clause | Consistent snapshot into a new file; original unchanged. | The archive snapshot equals the live history at export time without copying the live file. | Copying the live file plus journal. | `test_workspace_archive` (exportContainsEverything) |

Limitations:

- No ZIP64: one archive and every entry stay below 4 GiB; larger songs are refused (`ws.archive.too_large`).
- No compression: archives are about the size of the snapshot plus assets.
- Licence statements are recorded as the musician wrote them; nothing judges whether they are sufficient.
- Third-party ZIP tools and a second machine were not used (optional real validation).
