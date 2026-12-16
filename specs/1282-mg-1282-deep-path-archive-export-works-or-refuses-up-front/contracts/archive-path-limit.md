# Contract: archive export path limit

- `studio export --format archive --out DIR` and every other caller of the archive export: when the deepest path would be
  at least 259 characters (Windows; the conservative bound of MG-1139), exit with the refusal exit, error code `ws.archive.path_too_long`, message as in
  data-model.md; DIR and the temporary folder hold no new entry afterwards.
- `--overwrite`: the existing archive is replaced only by a finished, read-back archive; on a refusal or failure it is
  unchanged (FR-007). The export manifest is written after the archive, as its own atomic save.
- Manifest not saved after the archive is in place (FR-008): exit 3, the message says the archive was written but its
  manifest was not; an old manifest is removed, or named as still there when it cannot be removed. The other export
  formats and `studio album export` follow the same rule (FR-014).
- Files in place whose folder could not be flushed (FR-017, Linux and macOS): exit 0, every file and the manifest are
  written, and `warnings` holds one line that starts with `studio.io.folder_flush: `. `exportArchive` succeeds with the
  reason in `ArchiveReport::folderNotFlushed`. Two cases still exit 3 here: the older `midigenesis`
  commands, although the new file is in place, and `studio export --format package`, which removes its own staging folder
  and leaves an existing package unchanged.
- Which manifest is removed (FR-012): only one whose bytes are those read before the export wrote anything. The
  message has file names only (FR-013).
- `platform::saveAtomic`, `writeTextAtomic` and `midi::writeFileAtomic`: `io.folder_flush` when the file was replaced and
  only the folder flush failed; `io.rename` now always means that nothing was replaced (FR-011).
- Without `--overwrite` (FR-015): `platform::placeNewFile` gives the archive its name only when the name is free, in one
  step (a rename that never replaces, else a hard link), after the file was flushed; the naming is flushed too (FR-016).
  A name that was taken meanwhile: `ws.archive.exists`, exit 7, the file there unchanged. A disk that supports neither:
  `ws.archive.no_safe_name`, exit 3, found with two small probe files before the archive is built, nothing left behind.
- Failed replace: `ws.archive.io`, exit 3, the old archive unchanged, the system's reason in brackets (FR-009).
- Exit 7 ("refused") includes a path that is too long; its help text says so (FR-010).
- Otherwise: unchanged behaviour (MG-353/355/624/676/1139).
- Test `cli.archive_deep_path`: planted project; prints `archive_deep_path: OK` when the deep case refuses with the code
  and leaves no entry, and the short case and the deep-target/short-temp case export with equal manifest entries.
