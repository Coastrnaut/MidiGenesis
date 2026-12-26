# Contract: the stop key of `factory run`, `factory rerun` and `factory interleave`

## Texts (error channel; defaults for the owner)

- At the start, only when the route can cost or stands in for one that can: "To stop: press Ctrl+C once. Songs under way are finished and
  stored, and no further song starts. Press it twice to end at once; a song under way may then have been charged and is lost." With one run
  folder also: "From another window: factory stop --run DIR"
- First press: "Stopping: no further song starts. Songs under way are finished and stored. Press Ctrl+C again to end at once; a song under
  way may then have been charged and is lost."
- Second press: "Ending now. If a song is under way and its whole answer has not come, it is recorded as uncertain: it may have been charged,
  and only factory rerun sends it again."
- At the end of a run or an interleave that the key stopped: "Stopped by Ctrl+C. The same command goes on with the songs that have no attempt
  yet. A song that is uncertain or refused is sent only by factory rerun; factory status names them."
- At the end of a rerun that the key stopped: "Stopped by Ctrl+C. factory status shows what became of the song. The same command sends it again,
  which may be charged again."
- When Claude Code is ended while it is asked for its version or its options: "the run was ended before Claude Code was started; nothing was sent"

Standard output doesn't change. A command that the key stopped ends with 5: also when the last or only song was ended, a rerun, an interleave,
and when the end came before the first song. A program that is ended at the third press or at the time limit ends with 5, too.

## In the program

## What counts as a press

| What comes | Counts as |
|---|---|
| Ctrl+C (SIGINT) | a press; within a second of the one before it, the same press (a key that is held down) |
| Ctrl+Break | the second press |
| the closing of the console, a logoff or a shutdown (Windows); SIGHUP or SIGTERM (Linux, macOS) | the second press; when the run is ending already, nothing |

`platform::StopKey key(stop, first, second)` handles the key while it lives; one at a time. `StopKey::asked()` and `StopKey::endNow()` can be
read from any thread and are false when no key is held.
