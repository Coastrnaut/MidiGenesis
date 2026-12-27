# Data Model: MG-1310

No stored data changes. The test reads:

| Source | Read how | Used for |
|---|---|---|
| `workspace.sqlite`, `workspace.sqlite-wal` | plain file bytes | occurrences of A and B (the independent side) |
| `blobs` rows of kind `draft` | read-only SQLite after close | expected occurrences of A |
| `prompt_history` row of A | read-only SQLite | `prompt_text = ''`, `brief_json = ''`, `erased_at` set |
| prompt history of B | `composer::reusePrompt` on a reopened song | B reusable |
