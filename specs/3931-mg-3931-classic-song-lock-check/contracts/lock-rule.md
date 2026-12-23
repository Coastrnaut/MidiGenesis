# Contract: the lock rule (`midigenesis/workspace/lock_rule.h`, mg_core)

- `LockDelta lockDelta(const Composition& before, const Composition& after)`.
- `Status checkLockRule(before, after, const LockDelta& delta, LockStep step, ListeningAids aids = Strict)`.
- `Status checkPersonEdit(before, after, ListeningAids aids = Strict)`: `LockChange` when the delta changed, else `Edit`.
- `Status checkPersonApproval(before, after)`: `Edit`; a changed delta is refused first.

Answers, in this order, with the texts that song folders gave before (the first one now also names the locks):

| Case | Code | Text |
|---|---|---|
| approval with other locks | `ws.service.locked` | `lock changes need kind lock_change; this change clears <locks>[ and sets <locks>]` |
| locked material differs | `ws.service.locked` | `change alters locked material: <locks>[; section:<name> notes <ids>]` |
| a lock change also changes content | `ws.service.lock_change_content` | `a lock_change may change only locks, but it also changes the content of <locks>; ...` |
| locked bars heard differently | `ws.service.locked` (`ws.service.lock_change_content` in a lock change) | the text of MG-3561 |

Studio (`StudioDocument`):

- `apply`: operation, then the rule, then the question of MG-2213, then the change. A refusal returns false, sets
  `lastErrorCode()` to the code and gives the text; the song, undo steps, unsaved mark and token stay.
- `bool setComposition(song, label)`: checked like an edit; false when refused.
- `approve`: after the token check, `checkPersonApproval`.
- `loadSong`, `load`, `recover`, `undo`, `redo`: unchecked in a classic song.
- `loadForComparisonWithoutLockCheck(song, CompareLoadKey)`: only the comparison panel can make the key. Classic documents
  only.
