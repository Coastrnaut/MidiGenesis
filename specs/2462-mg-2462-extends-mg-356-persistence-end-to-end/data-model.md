# Data Model: MG-2462

No stored change. New in-memory types in include/midigenesis/workspace/request_journal.h:

- `ReviewEntry { ProposalRecord proposal; AttemptId key (optional: empty when the result has no attempt);
  std::size_t folded; std::vector<ProposalId> foldedProposals; }`
- `ReviewList { std::vector<ReviewEntry> entries; std::size_t foldedTotal; }`

Rules: one entry per key, the oldest pending proposal; `folded` = later pending proposals of the same key; a proposal
whose candidate has no attempt or whose attempt has no journal entry is its own entry; a chain longer than 64 hops stops
at the 64th and is reported as its own key (never merged by guess).

Test-only types (tests/support): `NoteRow { std::string track; int64 start; int pitch; int64 duration; int velocity; }`,
`PendingQueues { proposals, decisions, queuedTasks }` (sorted id lists).
