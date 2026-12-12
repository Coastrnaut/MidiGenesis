# Data Model

## SemanticCheck
- `status`: `passed` | `not_needed`.
- `findings`: count of findings the placement added (0 on success).
- `rules`: "merge_semantic" (MG-745).
- `baseRevision`, `headRevision`: revision id text.

## DisjointAccept
- `commit` (CommitResult), `check` (SemanticCheck), `placed` (bool).
