# Contract: the shared wait of a close

## `ws::WriteWait` (Qt-free)

- `left()`: milliseconds that the next write may wait: what is left of the total, or a short wait (250 ms) if that is more. The short waits add up to 1000 ms at most; then it is 0. A test or a single short look can set both to 0.
- `waited(ms)`: adds a wait, at most `left()`: an overrun is not taken from later writes. A negative value is ignored.
- `renew()`: nothing is spent any more.

## `ws::WorkspaceStore`

- `shareWriteWait(WriteWait*)` gives the store the object, or takes it away with null; it returns the one before. `ws::SharedWriteWait` does both for one block.
- `write()` with an object: waits at most the smaller of the store's own waiting time and `left()`, adds the real wait, and answers `ws.store.busy` as before. With `left()` 0 it still tries once.
- `write()` without one: as before.
- Reading, committing and everything after the lock is taken: as before.
- A store that wraps another one hands the object on (`HealthGuardedStore`).

## The window's close

1. A close starts with a fresh `WriteWait` of 5000 ms. When edits wait for their save, it first looks whether the song is held (`heldWhileClosing`, 250 ms at most, counted). If it is, `keepWaitingEdits` writes them into the file of the kept edits before the first write of the close waits. Not when Windows ends the session: MG-4370 has kept them already.
2. These steps use it: an unsaved answer of an AI action window, the unsaved answers and rejections of the composer session, the view, `StudioDocument::shutdown`.
3. It is renewed when a question has been answered, and before each Retry save.
4. While the window closes, an automatic save that is due (checkpoint timer, waiting edits on the window's thread or in the background, view timer) first asks `StudioDocument::heldWhileClosing`. It takes the write lock for 250 ms at most and gives it back. With the song held, the save is put off without a failure (the save state stays as it was), and the lock is asked for again after 5 s at the earliest. Otherwise the save runs as usual. The writer thread gets no edits while the song is held.
5. When a question blocks the window, and when a save of edits is put off, `StudioDocument::keepWaitingEdits` writes the waiting edits into the file of the kept edits (MG-4370, state "not_stored_yet", reason `ws.autosave.flush`). The file stays while they wait on the same stored version and goes with the save that moves it on.
6. `StudioDocument::setClosing(false)` with the window still open starts a save that was put off at once (SC-007: in the window's next turn). Edits that the person has just given up are not started.
7. Everything else that writes while a question is open waits as usual.

## `SessionService::recoverAfterRestart`

With nothing to move it returns the same report as before, without a write transaction.

## For tests

`SqliteWorkspaceStore::watchWritesForTest(f)`: `f(allowedMs, began)` after each attempt to take the write lock.
