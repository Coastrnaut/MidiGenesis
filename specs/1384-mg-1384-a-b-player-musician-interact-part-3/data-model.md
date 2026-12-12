# Data model

| Item | Fields | Rules |
| --- | --- | --- |
| Fair request | track, first bar, last bar (0 and 0: whole song), seed, setting | track exists and isn't locked; first bar <= last bar; seed >= 0 |
| Setting | `fits-tracks`, `fits-tracks-motif` | exactly one |
| Fair pair | task, candidate A, candidate B, seed, same notes or not | only when both are stored |
| Origin | recorded or not, seed, tracks, bars, starting version, method label | read from job records only |
| Verdict | fair or not, list of differences | fair only if seed, tracks, bars and starting version are recorded and equal |

Stored records: the existing task, job and candidate records.
