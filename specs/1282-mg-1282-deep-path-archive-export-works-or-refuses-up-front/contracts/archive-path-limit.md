# Contract: archive export path limit

- `studio export --format archive --out DIR` and every other caller of the archive export: when the deepest path would be
  at least 259 characters (Windows; the conservative bound of MG-1139), exit with the refusal exit, error code `ws.archive.path_too_long`, message as in
  data-model.md; DIR and the temporary folder hold no new entry afterwards.
- `--overwrite`: the existing archive is replaced only by a finished, read-back archive; on a refusal or failure it is
  unchanged (FR-007). The export manifest is written after the archive, as its own atomic save.
- Otherwise: unchanged behaviour (MG-353/355/624/676/1139).
- Test `cli.archive_deep_path`: planted project; prints `archive_deep_path: OK` when the deep case refuses with the code
  and leaves no entry, and the short case and the deep-target/short-temp case export with equal manifest entries.
