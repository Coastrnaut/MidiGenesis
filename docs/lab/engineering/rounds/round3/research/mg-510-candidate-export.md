# MG-510 Candidate export: research notes

Round 3 research note (one file per feature). Sources S904 and S905 are registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md; both were read live on 2026-12-01 as read-only page fetches. Claims are paraphrased.
Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S904 | RFC 8493, The BagIt File Packaging Format (2018) | 2.1.3; 2.2.1; 2.4; 3 | A package lists every payload file exactly once with a checksum (SHA-256 and SHA-512 supported); complete when every listed file exists, valid when every checksum verifies. | A manifest with per-file SHA-256 and the version identities ties exported files to the exact version and makes mix-ups or tampering detectable. | MIDI meta events only; no manifest. | `core.candidate_export_standalone` |
| S905 | Microsoft Learn, CreateHardLinkW | Parameters; Remarks | A hard link is a new directory entry for an existing file on the same volume (NTFS, files only). | Publishing a complete temporary file under its final name with a hard link never replaces an existing file. | Check-then-write; MoveFileEx without replace. | `core.candidate_export_standalone` |

## Design summary

- Exports are derivatives: the workspace is only read.
- Manifest (mg.candidate-export/1) with version, content and score identities, candidate/record/origin when known, main's
  token at export time and every file's size and SHA-256; the bundle carries its own manifest of its entries.
- No overwrite: names checked first, hard-link publication, cleanup of only this export's files on failure.

## Limitations

- Hard links require NTFS and the same volume; elsewhere a checked rename is used, with a small race window.
- WAV files are previews from the built-in oscillator renderer, not production renders; no listening claim is made.
