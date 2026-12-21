# Data model: MG-1807 (result schema mg.evidence.backup/1)

- `from`, `to`: the paths as given (UTF-8).
- `dry_run`: bool. `max_bytes`: integer.
- `counts`: {copied, unchanged, conflicts, excluded}.
- `copied`: [relative path] (sorted). `conflicts`: [relative path] (sorted).
- `excluded`: [{path (relative, '/' separators; folders end with '/'), reason (key_or_token | over_size_limit | sealed | key_path | vcs | not_regular), bytes (only for over_size_limit)}] (sorted by path).
- `owner_step`: "Committing and pushing the private repository stays the owner's step; this backup ran no repository command."
