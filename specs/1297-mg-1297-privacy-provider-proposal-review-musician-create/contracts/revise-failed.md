# Contract: reviseFailedRevision (mg::orch, Qt-free)

`Result<RevisionRequestView> reviseFailedRevision(ws::WorkspaceService& song, ws::IdGenerator& ids,
std::string_view requestId, std::string text, const TaskActor& actor, ws::UtcTime at)`

1. Refuses before reading: agent caller -> `orch.revision.not_permitted`; read-only -> `ws.service.read_only`.
2. Unknown id -> `orch.revision.unknown`; state not failed/refused -> `orch.revision.not_failed` (message names the state).
3. Copies the stored spec (parent, region, tracks, notes, route, profile, model, mock, inclusions, typed or exact edit),
   replaces the text, sets `revises = requestId`, and calls `saveRevisionRequest` (its errors pass through, nothing
   written on refusal).
4. Never calls beginRevisionDispatch, applyOfflineRevision or any provider; returns the new request's view
   (state saved, dispatches 0, revises = requestId).
