# Data Model: MG-4670

No new or changed fields.

- **SongProposal** (`src/mcp/workspace.cpp:592-602`, in memory): `id`, `baseToken` (revision token it was prepared on),
  `envelope` (whole proposed song), `transactionJson`, `diff`, `engineSwaps`.
  - Lifecycle: created by `workspace.revise_song`; removed only by a successful `workspace.commit_song`; a refused commit
    (any code) leaves it unchanged (FR-003); dropped when the session closes.
  - Validation added: `baseToken` must equal the song head token at commit time (FR-001).
