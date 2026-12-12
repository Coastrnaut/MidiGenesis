# Data model

| Item | Fields | Rules |
| --- | --- | --- |
| Fair request | track, first bar, last bar (0 and 0: whole song), seed, setting | track exists, isn't locked and is the only one with its name; first bar <= last bar; seed >= 0 |
| Setting | `fits-tracks`, `fits-tracks-motif` | exactly one |
| Fair pair | task, candidate A, candidate B, extra plain candidate (motif setting only), seed, same notes or not | only when both are stored |
| Origin | recorded or not, seed, tracks, bars, starting version, method (plain, one of the settings, or another) and its label | read from job records only |
| Verdict | fair or not, list of differences | fair only if seed, tracks, bars and starting version are recorded and equal and the methods differ in exactly one setting |

Stored records: the existing task, job and candidate records.
