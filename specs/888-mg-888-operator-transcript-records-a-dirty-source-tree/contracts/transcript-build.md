# Contract: transcript header build block (MG-888 addition)

- `source_commit`: the studio host's `version` `sourceCommit`, verbatim when it is a commit id or a commit id with the
  `-dirty` suffix (the build was configured on a tree with uncommitted or untracked files); `null` when `unknown`.
- `source_dirty`: `true` (dirty configure), `false` (clean configure), `null` (commit unknown). Written for every
  program by the wrapper from MG-888 on; optional for readers of older transcripts.
- `op verify --schema` accepts both forms and refuses any other `source_commit` string (`schema_invalid`, field
  `build.<program>.source_commit`).
- `op replay` (MG-740) compares `source_commit` verbatim: a clean and a dirty build of one commit are a build difference.
