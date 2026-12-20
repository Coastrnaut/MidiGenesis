# Contract: song workspace guards (MG-2181)

## Checkpoint origin
`WorkspaceService::checkpoint(branch, reason, draft, caller, std::optional<SessionId> session = std::nullopt)`: stores
the session as the checkpoint's origin. Unknown session ids are refused by the store's foreign key (ws.store.constraint).
`CheckpointOptions::session` (optional): the scheduler passes it on every write.
`classifyCheckpointOrigin(StoreReader&, const CheckpointRecord&, const std::optional<SessionId>& resuming)`:
- recorded session == resuming -> verified
- recorded session exists, != resuming (or resuming empty) -> other_session
- recorded session not found -> missing_session
- no recorded session -> unknown
Sentences: "These unsaved drafts were saved by this session." | "These unsaved drafts were saved by another session;
check them before using them." | "These unsaved drafts name a session this song no longer has; check them before using
them." | "These unsaved drafts do not say which session saved them; check them before using them."

## Cross-role clashes
`BatchReport::crossRoleClashes`: filled when two or more jobs merged and the merged draft was stored; every MG-1471 clash
of the merged song whose part A and part B are tracks in the note footprints of two different merged jobs and which the
base song does not have (same parts, pitches and tick). Not part of digest().
