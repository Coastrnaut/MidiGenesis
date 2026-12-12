# Research: Citation check drops the old docs/pdf fallback

- **Decision**: Keep the list type with one entry.
  **Rationale**: The repeatable option and the "first existing folder" rule stay unchanged, so the rest of the code and the report shape do not move.
  **Alternatives considered**: A single string: rejected, it would change more lines for no gain.

- **Decision**: Compare in a planted tree: a temporary copy of the script (old and new) beside a planted `docs/lab/pdf`.
  **Rationale**: The default folders are found from the script's own place, so only a copy exercises the default without a real cache.
  **Alternatives considered**: Running on the real paper: rejected, the real cache is not in this worktree and is not needed.
