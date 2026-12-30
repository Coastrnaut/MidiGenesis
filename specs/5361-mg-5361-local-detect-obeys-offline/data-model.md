# Data model: MG-5361

Nothing is stored. New in the options and results of a look:

| Name | Meaning |
|---|---|
| `LocalDetectOptions::liveNetwork` | reads the person's network settings now; empty: no check (the look after "Allow") |
| `DetectState::Offline` (`offline`) | the network mode is Offline, or it was chosen while the look ran |

After Offline a result has no offer and names no server that needs its key. `requests` stays the number of requests that were started.
