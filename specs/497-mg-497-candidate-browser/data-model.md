# Data model: MG-497 Candidate browser

Read-only projections; nothing is stored.

- **CandidateStatus**: `undecided | approved | rejected | revise | stale`. Newest patch decision for the candidate wins
  (approve/reject/revise); otherwise `stale` when the session branch head token differs from the record's base token;
  otherwise `undecided`. Free-standing candidates: compared with the head of the record's branch (or main).
- **CandidateRow**: `candidate` (record hash), `task`, `taskKey` ("" when no session), `session` (optional),
  `branch` (session branch name or "none"), `candidateBranch`, `section` ("whole song" | section label | "bars a-b" |
  "unknown section"), `wholeSong`, `fromBar`, `toBar`, `role`, `providerProfile`, `model`, `mock`, `added`, `removed`,
  `modified`, `baseRevision`, `createdAt`, `status`, `baseMoved`, `queue`, `storageIndex`; `text()`.
- **CandidateFilter**: optional `task` (task id string), `branch`, `section`, `provider`, `status`; `matches(row)`.
- **CandidateBrowser**: `rows` (FR-006 order), `notes`; `facets()` -> distinct sorted values per filter; `text()`.
