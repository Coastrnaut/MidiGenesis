# Contract: shared note-level lock and scope check (MG-655)

Qt-free, part of mg_core (workspace module). Deterministic: every returned id list is sorted ascending and unique.

- `validateDeclaredScope(scope, before, after) -> Status` : ok or `ws.service.scope`.
- `changedNoteIds(before, after) -> ids` : added, removed, moved or altered notes (a note moved to another track counts).
- `outOfScopeNoteIds(before, after, scope) -> ids` : changed notes with no version in scope.
- `lockedSectionNoteChanges(before, after) -> [(label, ids)]` : locked sections of `before` in label order, each with the
  changed note ids whose before or after version sounds in the section; sections with no changed note are omitted.
- `noteInLockedSection(spans, note) -> bool` : sounding overlap with any span from `lockedSectionRegions`.
- `describeNoteIds(ids) -> text` : at most 20 ids, comma-separated, then ` (+N more)`.

Commit path: `ChangeRequest.declaredScope` (optional). Order of checks in prepare: existing actor/kind/branch/stale/lock
checks, then declared scope (validate, then out-of-scope). Merge path: section-locked notes are `locked` conflicts and
listed in `StagedMerge.droppedNotes`; the result is checked against the merge scope (`ws.merge.out_of_scope`).
