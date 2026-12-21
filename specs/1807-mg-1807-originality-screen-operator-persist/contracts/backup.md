# Contract: mg_evidence backup (MG-1807)

`mg_evidence backup --from SRC --to DEST [--max-mb N] [--dry-run] [--json]`

- Exit 0: done (conflicts allowed). Exit 2 usage (missing option, --max-mb not 1..90). Exit 7 refused: `evidence.backup.same_or_nested` (DEST equals, is inside or contains SRC), `evidence.backup.no_destination` (DEST is not an existing folder), `evidence.backup.no_source`, `evidence.backup.sealed_source` (SRC path has a sealed or key-path component). Exit 3 io: `evidence.backup.copy_failed` (after the walk; the temporary file is removed).
- Folder exclusions (not entered): name contains `holdout` -> sealed; `.ssh` `.gnupg` `keys` `secrets` `credentials` -> key_path; `.git` -> vcs (case ignored).
- File exclusions: non-regular -> not_regular; key/token names and types (spec FR-003) -> key_or_token; size > limit -> over_size_limit.
- Never deletes, moves, renames or overwrites a destination file. No repository command. Text output: one line per copied/conflict/excluded entry and a summary plus the owner-step line.
