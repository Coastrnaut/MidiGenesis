# Contract: the answer of a background save (MG-4265)

Extends the contracts of MG-342 (autosave), MG-547 (background save), MG-563 (uncertain save) and MG-4132 (before an action).
No function is added or changed in its signature.

## `FlushResult EditAutosave::finishAsync(ticket, result)`

`newer` = edits completed since `takeDue()`.

1. Error `ws.service.stale` and the edits in flight are stored already (see below): they aren't kept. Nothing newer, or
   nothing stored after them: `Committed`, `confirmed = true`, no `commit`; `newer` stays pending with a deadline.
   Otherwise rule 3 for `newer`. Edits that are left keep `kept()` as it was before the answer.
2. Error `ws.bridge.noop`: `NoChange`. `newer` stays pending with a deadline; the badge is pending.
3. A refusal (`isRefusal`), keep mode off: `Refused` with the error.
   - `newer` empty: as before.
   - `ws.service.stale`: `newer` stays pending, no deadline, the badge is failed, the bridge keeps its version, and
     `keptAfterRefusal()` is true (MG-4132: later refusals keep it too, until `releaseKept()`).
   - any other refusal: `newer` stays pending with a deadline, the badge is pending.
   - `shownReplaced` is false when `newer` isn't empty.
   - the first edit of `newer` is renamed to the names of the refused edits and its own, joined by "; ".
4. Keep mode on, and storage failures: as before.

## `FlushResult EditAutosave::flush()` / `retry()`

On `ws.service.stale` the stored check runs over all pending edits. When only the first ones are stored and nothing after
them, the rest is stored in the same call; the result is that of the rest.

## Stored already

- the current version holds the music of the last edit (MG-563), or
- the versions directly after the bridge's version have, one after the other, the content hashes that `editSequence` would
  have written for the first edits (an edit equal to the one before it has no version). At least one version must match.

Read only. A read error counts as "not stored".

## `QString StudioDocument::storePendingEdits()`

The text names the edits that are unsaved after the attempt.
