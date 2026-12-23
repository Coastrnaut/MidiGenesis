# Data model: MG-4307

No new file and no new field. The ending of a batch (state, code, text; status file and page):

| Reading after the song | Network mode | Songs left | Ending |
|---|---|---|---|
| settled | any | 0 | as today: "done", or waiting for the release |
| missing | sends | any | as today: paused, `factory.usage_unsettled` (or the wait of `--wait-for-reset`) |
| missing | refuses | 1 or more | as today: paused, code of the mode, text A |
| missing | refuses | 0 | paused, code of the mode, text B (new) |
| any | the song itself was stopped by the mode | 1 or more | as today, text C |
| any | the song itself was stopped by the mode | 0 | paused, code of the mode, text D (new) |

"Songs left": songs of this start that no worker has taken. The song's record keeps `budget.settled: false` and the event `unsettled`. Texts: [contracts/endings.md](contracts/endings.md).

**Answer of a request whose wait was ended**: kind Offline (`net.offline`) or refused by policy (`net.local_only`), no HTTP status, booked as not sent.
