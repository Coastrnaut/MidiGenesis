# Contract: held files

## Platform layer

- `bool tryWhileHeld(const std::vector<path>& files, const std::function<bool()>& step)`: true when `step` said it is finished. `step` returns false only for a failure that a hold can explain. False: the limit is over or no file is held. Never throws by itself.
- `path heldFile(const path& fileOrFolder)`: empty when none is held. Windows only; elsewhere always empty.
- `std::chrono::milliseconds setHeldFileWait(std::chrono::milliseconds)`: this thread only.
- `Status renameFolder(const path& from, const path& to)`: one rename, never onto an existing folder; `io.rename` with "another program has <file name> open" or the system's text.
- `saveAtomic`, `replaceFile`, `checkReplaceable`, `readLimited`: codes unchanged. A hold beyond the limit is `io.rename` or `io.open`, with "another program has it open".

## Runner

- A renewal that fails: `factory.runner_superseded` (another name), `factory.runner_lost` (no lock), `factory.lock_held` (held), `factory.lock_unreadable` (damaged), `factory.lock_claimed` (reserved by another runner), or the save's own code.
- Codes that end a run: `factory.runner_superseded` (exit 5, as today, only when another name was read), new `factory.runner_lost` (lock gone, exit 5) and `factory.lock_held` (exit 5). `status.json` is written for the two new ones, and never when another runner is named.
- `factory.log_unreadable` (stopped, exit 5): it could not be told for 120 seconds whether the next song was started before.
- `consent.unreadable` (paused, exit 4): the approval can't be read because another program holds it.
- `attemptsSeen(run, cell)`: the last attempt that was seen, and whether it could be told.
- Event lines: `lock_wait` when a song begins to wait (with its number when it is booked), `lock_free` when it goes on, `song_taken` when another runner has made the attempt. Existing kinds are unchanged.
- `RunOptions::onWaiting(text)`: the line of FR-013, and an empty text when the wait is over. The window shows it.
- `io.rename` for a record that can't be rewritten stays, its message names the file.
