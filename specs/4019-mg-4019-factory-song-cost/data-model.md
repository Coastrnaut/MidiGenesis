# Data model: MG-4019

## SongCostReport

| Field | Meaning |
|---|---|
| `costs` | MG-1376's report of the same folder, picks included |
| `attempted` | number of songs with at least one attempt |
| `songs` | one `SongCostLine` per attempted song, by number |
| `attemptTimes`, `songTimes` | `TimeSummary` of all attempts, and of the accepted songs |
| `routes` | one `RouteLine` per route that occurs, in the order cli, api, mock, unknown |
| `outcomes` | MG-2354's `OutcomeTally`; unit names are the cell numbers |
| `toRead` | songs in the group "answered without usable music" whose reply waits for a person (state `held`) |

## SongCostLine

`cell`, `title`, `accepted`, `cost` (a `CostSum` of all its attempts), `seconds` (sum of the known times), `missing` (attempts without
a time).

## TimeSummary

`count`, `min`, `p50`, `p90`, `max` in whole seconds, `missing`. With `count` 0 the four values have no meaning and are shown as none.
A song with a missing attempt time is missing itself.

## RouteLine

`route` (`cli`, `api`, `mock`, `unknown`), `cost` (`CostSum`, its `attempts` is the number of attempts), `seconds`, `missing`.

## Attempt to unit outcome

| Last word on the attempt | Tally |
|---|---|
| `replied` (stored whole, or kept by a recovery) | kept |
| `held`, `incomplete` | answered without usable music |
| `sending`, `uncertain`, no readable record | possibly charged (uncertain) |
| `refused`, `failed` | by failure kind and research.md R2 |
| no attempt | never tried |
