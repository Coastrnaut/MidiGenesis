# Data model

No file format changes. `runner.lock` keeps `pid`, `start_time`, `host`, `started_at`, `heartbeat_at`, `owner`, `epoch`. `runner.lock.claim` stays a folder; it now holds one empty file with its maker's owner token as the name, so that only the maker gives it back.

## The lock as a runner sees it

| Answer | When | A song that is due |
|---|---|---|
| Mine | readable, own name | starts if the last renewal is younger than 90 s; otherwise the runner renews first |
| Unreadable | held, or damaged | waits |
| Other | readable, another name | the run ends: `factory.runner_superseded` |
| Gone | no file at two looks | the run ends: `factory.runner_lost` |

## Renewal

`renewed`: the moment of the last success (at first: the take), on both clocks. Its age is the longer of the two measures (FR-018).

- success: `renewed` = now, `givenUp` = false
- failure of a try that began at an age of more than 120 s: `givenUp` = true with the reason (held, damaged, reserved, system error); next try after 5 s at most
- `givenUp` at a look, or a wait for the lock of more than 120 s: the run ends with `factory.lock_held`; songs under way end and are saved, and the renewals go on until then

## A song's attempt

`expected`: the last attempt that this run knows of: 0 for a normal song, the number at the start for a rerun.

- none above `expected` seen, and the folder `attempt-(expected + 1)` could be made: the song is this run's
- one above `expected` seen, or the folder is there: event `song_taken`, nothing is sent, next song
- it can't be told: the song waits; after 120 s `factory.log_unreadable`

A booked song that waits for the lock keeps its record "sending". It becomes "refused" (`factory.run_stopping`, cost 0) when the wait ends without a start.

## Limits

| Name | Value |
|---|---|
| wait for a held file, any thread | 2.5 s |
| the window's thread | 0.25 s |
| the window's thread, final rename of a folder | 1 s |
| under the start lock, for the lock file | 0.1 s |
| no new song without a renewal | 90 s |
| takeover allowed, and the runner gives up after | 120 s |
