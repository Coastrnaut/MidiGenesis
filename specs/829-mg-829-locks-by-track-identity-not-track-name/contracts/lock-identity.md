# Contract: track lock identity (MG-829)

## orch::lockViolations(before, after, exempt)
- A locked track of `before` is matched in `after` by id (usable id), else by unique name, else by stored-order
  occurrence of its name (unusable id). Unmatched or changed (any field, incl. name and lock flag) = violation unless
  exempt.
- Exempt by violation key, identity key, or `track:<name>` for a unique name.
- Keys: `track:<name>` / `track:<name>#<position>`; note/chord/section/region keys unchanged.

## WorkspaceService::commit (ws.service.locked, ws.service.not_permitted)
- Lock key sets include per-track identity keys; a differing set needs kind lock_change by the person, otherwise
  `ws.service.locked` ("lock changes need kind lock_change") or `ws.service.not_permitted`.
- Refusal: `change alters locked material: track:<key> (track <n> of <total>)`.

## CompositionState LockUpdate
- `LockEdit.trackId` selects by id; a name matching several tracks: `orch.state.invalid_request`; unknown id or name:
  `orch.state.invalid_request` (existing "does not exist" text).

## Import into a workspace (readLegacy / importLegacy)
- Duplicate track names kept; every track gets a distinct non-zero id; missing or duplicated ids assigned in stored
  order above every used id; lock flags unchanged; songs with distinct ids unchanged.
