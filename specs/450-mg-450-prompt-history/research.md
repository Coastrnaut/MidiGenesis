# Research: MG-450 Prompt history

- **Decision**: A dedicated table with a deletion marker instead of storing prompts only in checkpoint drafts or events.
  **Rationale**: drafts and events are immutable (content-addressed blobs, append-only events), so real deletion needs a
  mutable row; S534 (secure_delete overwrites deleted content in the file). **Alternatives**: events (cannot delete),
  draft history (cannot delete), separate file (second master).
- **Decision**: Deletion erases the text but keeps a dated marker, and tells the musician that backups and exports may
  retain earlier copies. **Rationale**: S804 (erasure applies to live systems; backups may keep data until overwritten
  if put beyond use, and people must be told what happens there); autocreator.md section 5 ("explain that backups/exports
  may retain prior copies"). **Alternatives**: rewriting backups (destroys verified snapshots), silent deletion.
- **Decision**: Search is ASCII case-insensitive substring. **Rationale**: S805 (SQLite LIKE folds only ASCII case by
  default; ICU is needed for full Unicode folding) - the same rule is implemented in the core for both stores so the
  memory and SQLite stores agree. **Alternatives**: full-text index (extra module, not needed at 5,000 entries).
- **Decision**: History independent of transcripts. **Rationale**: autocreator.md section 5 (raw provider data is
  distinct from the user-authored prompt) and MG-491 (transcripts off by default).
