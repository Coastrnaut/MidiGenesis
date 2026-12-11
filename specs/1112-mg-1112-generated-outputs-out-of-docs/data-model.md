# Data model: MG-1112

- **Move row** (`move-table.tsv`, tab-separated, LF): `old_path`, `new_path` (or `build:<relative>` when untracked),
  `generator`, `base_sha256`, `new_sha256`, `readers` (`;`-separated; empty only when untracked),
  `difference` (`none` or `self-path`). Rule: `base_sha256 == new_sha256` unless `difference = self-path`.
- **Residual row**: `path`, `reason` (only `amendment-b-pending` is allowed).
- **Recount entry**: commit, rule version, generated-marker files under `docs/` (count and list).
