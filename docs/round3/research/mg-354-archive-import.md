# MG-354 Archive import: research notes

Two new sources (S772, S773) and one registered source (S771) inform MG-354.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S772 | Microsoft Learn, Naming Files, Paths, and Namespaces | Naming Conventions; Fully Qualified vs. Relative Paths | Reserved characters, control characters, device names (also with extensions), no trailing dot or space, `.`/`..` and drive-relative forms; do not assume case sensitivity. | Names passing these rules cannot leave the staging folder or open a device. | Canonicalise then compare prefixes only (device names and trailing dots are normalised away). | `core.workspace_archive_import_standalone` |
| S773 | Fifield, A better zip bomb (USENIX WOOT 2019), abstract | Abstract | Overlapping entries give a non-recursive bomb with quadratic growth. | Overlap, declared ratio and sizes checked from the directory alone stop bombs before any data is read. | Streaming decompression with an output cap (compressed entries are refused instead). | `core.workspace_archive_import_standalone` |
| S771 | PKWARE APPNOTE 6.3.10 | 4.4.2, 4.4.4, 4.4.5, 4.4.15, 4.4.17.1 | Host byte, flag bits, stored method, external attributes, name form. | Link and special-file types and folder entries are recognised from the attributes. | Trusting names only. | `core.workspace_archive_import_standalone` |

Limitations:

- Only MidiGenesis archives (stored entries) are importable; generic ZIP files are refused.
- S773 was read at abstract level only.
- An archive claiming a newer schema is refused from its manifest (`ws.restore.schema`) before extraction; the MG-347
  and MG-349 verifications remain as second lines.
