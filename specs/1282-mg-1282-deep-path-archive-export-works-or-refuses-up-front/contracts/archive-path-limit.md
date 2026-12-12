# Contract: archive export path limit

- `studio export --format archive --out DIR` and every other caller of the archive export: when the deepest path would be
  at least 259 characters (Windows; the conservative bound of MG-1139), exit with the refusal exit, error code `ws.archive.path_too_long`, message as in
  data-model.md; DIR and the temporary folder hold no new entry afterwards.
- `--overwrite`: the existing archive is replaced only by a finished, read-back archive; on a refusal or failure it is
  unchanged (FR-007). The export manifest is written after the archive, as its own atomic save.
- Manifest not saved after the archive is in place (FR-008): exit 3, the message says the archive was written but its
  manifest was not; an old manifest is removed, or named as still there when it cannot be removed. The other export
  formats follow the same rule. When only the folder flush failed after the replace (not reported on Windows) the code
  is `ws.archive.folder_flush`.
- Failed replace: `ws.archive.io`, exit 3, the old archive unchanged, the system's reason in brackets (FR-009).
- Exit 7 ("refused") includes a path that is too long; its help text says so (FR-010).
- Otherwise: unchanged behaviour (MG-353/355/624/676/1139).
- Test `cli.archive_deep_path`: planted project; prints `archive_deep_path: OK` when the deep case refuses with the code
  and leaves no entry, and the short case and the deep-target/short-temp case export with equal manifest entries.
