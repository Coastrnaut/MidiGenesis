# Data model

No file format changes. `runner.lock` keeps `pid`, `start_time`, `host`, `started_at`, `heartbeat_at`, `owner`, `epoch`; `runner.lock.claim` stays an empty folder.

## The lock as a runner sees it

| Answer | When | A song that is due |
|---|---|---|
| Mine | readable, own name | starts if the last renewal is younger than 90 s; otherwise the runner renews first |
| Unreadable | held, or damaged | waits |
| Other | readable, another name | the run ends: `factory.runner_superseded` |
| Gone | no file at two looks | the run ends: `factory.runner_lost` |

## Renewal

`renewedAt`: the time written with the last success (at first: the take). `failingSince`: the first failure after it, 0 when none.

- success: `renewedAt` = now, `failingSince` = 0
- failure: `failingSince` = now when it was 0; next try after 5 s at most
- now - `failingSince` > 120 s: the run ends with `factory.lock_held`; songs under way end and are saved, and the renewals go on until then

## Limits

| Name | Value |
|---|---|
| wait for a held file, any thread | 2.5 s |
| the window's thread | 0.25 s |
| the window's thread, final rename of a folder | 1 s |
| under the start lock, for the lock file | 0.1 s |
| no new song without a renewal | 90 s |
| takeover allowed, and the runner gives up after failing for | 120 s |
