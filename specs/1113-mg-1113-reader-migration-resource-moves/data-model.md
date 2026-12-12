# Data model: MG-1113

- **Wave table** `waves/<wave>.tsv` (tab-separated, LF), header line `# base <sha> wave <name>`; columns:
  `old_path`, `new_path`, `kind` (`resource` | `relinked` | `living` | `extract` | `no-reader`), `readers` (`;`-separated; required unless
  `no-reader`), `base_sha256`, `new_sha256`. Rules: `resource` rows have `base_sha256 == new_sha256`; `relinked` rows differ only in their own path or a relative link; `living` rows are data later features edit (the research register): the hashes record the move and only the paths are checked afterwards; `extract` rows
  name the extracted section and its new file's sha256 equals the extract of the base bytes; `no-reader` rows have
  an empty `new_path` and are not moved.
- **Manual queue** `manual-queue.tsv`: `source_path`, `commit`, `target_volume` (MG-1100 volume name).
- **Recount entry** (wave table footer): commit, count before, count after, rows moved (after = before - moved).
