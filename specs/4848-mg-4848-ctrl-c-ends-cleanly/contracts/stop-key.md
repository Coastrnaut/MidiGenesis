# Contract: the stop key of `factory run`, `factory rerun` and `factory interleave`

## Texts (error channel; defaults for the owner)

- At the start, only when the route can cost or stands in for one that can: "To stop: press Ctrl+C once. Songs under way are finished and
  stored, and no further song starts. Press it twice to end at once; a song under way may then have been charged and is lost." With one run
  folder also: "From another window: factory stop --run DIR"
- First press: "Stopping: no further song starts. Songs under way are finished and stored. Press Ctrl+C again to end at once; a song under
  way may then have been charged and is lost."
- Second press: "Ending now. A song under way is recorded as uncertain: it may have been charged, and only factory rerun sends it again."
- At the end of a run that the key stopped: "Stopped by Ctrl+C. The same command goes on with the songs that were not sent."

Standard output and the exit codes don't change: a stopped run ends with 5.

## In the program

`platform::StopKey key(stop, first, second)` handles the key while it lives; one at a time. `StopKey::asked()` and `StopKey::endNow()` can be
read from any thread and are false when no key is held.
