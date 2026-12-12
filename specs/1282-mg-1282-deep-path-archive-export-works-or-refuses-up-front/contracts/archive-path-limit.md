# Contract: archive export path limit

- `studio export --format archive --out DIR` and every other caller of the archive export: when the deepest path would be
  at least 259 characters (Windows; the conservative bound of MG-1139), exit with the refusal exit, error code `ws.archive.path_too_long`, message as in
  data-model.md; DIR and the temporary folder hold no new entry afterwards.
- `--overwrite`: the existing archive is replaced only by a finished, read-back archive; on a refusal or failure it is
  unchanged (FR-007). The export manifest is written after the archive, as its own atomic save.
- Manifest not saved after the archive is in place (FR-008): exit 3, the message says the archive was written but its
  manifest was not; an old manifest is removed, or named as still there when it cannot be removed. The other export
  formats and `studio album export` follow the same rule (FR-014). When only the folder flush failed after the replace
  (not reported on Windows) the code is `ws.archive.folder_flush` for the archive and `studio.io.folder_flush` for every
  other file.
- Which manifest is removed (FR-012): only one whose bytes are those read before the export wrote anything. A new
  manifest that is in place but whose folder was not flushed stays: `studio.io.folder_flush`, exit 3. The message has
  file names only (FR-013).
- `platform::saveAtomic` and `writeTextAtomic`: `io.folder_flush` when the file was replaced and only the folder flush
  failed; `io.rename` now always means that nothing was replaced (FR-011).
- Without `--overwrite` (FR-015): `platform::placeNewFile` gives the archive its name only when the name is free, in one
  step (hard link, else a rename that never replaces). A name that was taken meanwhile: `ws.archive.exists`, exit 7, the
  file there unchanged. A disk that supports neither: `ws.archive.io`, exit 3, nothing left behind.
- Failed replace: `ws.archive.io`, exit 3, the old archive unchanged, the system's reason in brackets (FR-009).
- Exit 7 ("refused") includes a path that is too long; its help text says so (FR-010).
- Otherwise: unchanged behaviour (MG-353/355/624/676/1139).
- Test `cli.archive_deep_path`: planted project; prints `archive_deep_path: OK` when the deep case refuses with the code
  and leaves no entry, and the short case and the deep-target/short-temp case export with equal manifest entries.
