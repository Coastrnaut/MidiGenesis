# Contract: archive export path limit

- `studio export --format archive --out DIR` and every other caller of the archive export: when the deepest path would be
  at least 260 characters (Windows), exit with the refusal exit, error code `ws.archive.path_too_long`, message as in
  data-model.md; DIR and the temporary folder hold no new entry afterwards.
- Otherwise: unchanged behaviour (MG-353/355/624/676/1139).
- Test `cli.archive_deep_path`: planted project; prints `archive_deep_path: OK` when the deep case refuses with the code
  and leaves no entry, and the short case and the deep-target/short-temp case export with equal manifest entries.
