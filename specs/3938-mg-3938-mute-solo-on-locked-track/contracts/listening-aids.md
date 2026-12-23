# Contract: listening aids of a locked track

Listening aids are mute, solo and group. Adds to `specs/3931-mg-3931-classic-song-lock-check/contracts/lock-rule.md`:

| Change of a listening aid of a locked track | Classic song | Song folder |
|---|---|---|
| edit in the studio, also together with a lock change | accepted | accepted |
| Undo, Redo, Restore in the studio | accepted | accepted |
| approval, partial acceptance, promotion, merge, compiled plan | refused, `ws.service.locked` | refused, `ws.service.locked` or the code of the merge |
| agent, MCP tool | refused | refused |
| command line, also undo, redo and restore | refused | refused |

- Any other change of the locked track in the same step refuses the whole step, naming the track.
- `WorkspaceService` treats `ChangeRequest::listeningAids = Allowed` as `Strict` unless the caller is the person, is interactive, and the kind is
  `manual_edit`, `lock_change`, `undo`, `redo` or `restore`.
