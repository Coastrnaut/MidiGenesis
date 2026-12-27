# Contract: held files

## Platform layer

- `bool tryWhileHeld(const std::vector<path>& files, const std::function<bool()>& step)`: true when `step` said it is finished. `step` returns false only for a failure that a hold can explain. False: the limit is over or no file is held. Never throws by itself.
- `path heldFile(const path& fileOrFolder)`: empty when none is held. Windows only; elsewhere always empty.
- `std::chrono::milliseconds setHeldFileWait(std::chrono::milliseconds)`: this thread only.
- `Status renameFolder(const path& from, const path& to)`: one rename, never onto an existing folder; `io.rename` with "another program has <file name> open" or the system's text.
- `saveAtomic`, `replaceFile`, `checkReplaceable`, `readLimited`: codes unchanged. A hold beyond the limit is `io.rename` or `io.open`, with "another program has it open".

## Runner

- Codes that end a run: `factory.runner_superseded` (exit 5, as today, only when another name was read), new `factory.runner_lost` (lock gone, exit 5) and `factory.lock_held` (exit 5). `status.json` is written for the two new ones, and never when another runner is named.
- Event lines: `lock_wait` when a song begins to wait, `lock_free` when it goes on. Existing kinds are unchanged.
- `io.rename` for a record that can't be rewritten stays, its message names the file.
