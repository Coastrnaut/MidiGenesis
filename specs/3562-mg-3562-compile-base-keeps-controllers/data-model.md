# Data Model: Compiling over a song names every controller it leaves out

No stored data changes. One computed value:

## Dropped controller (per track)

| Field | Meaning |
|---|---|
| track | name of the track (the compiled song's order) |
| controller | `program change`, `controller N` (0-127), `pitch bend`, `channel pressure`, `pressure on key N` |
| count | number of base events of this controller that the compiled track does not have |
| first bar, last bar | bars (from 1) of the first and last such event, from the compiled song's time map (the same as the base's: a different map is refused earlier) |

Rules:

- An event is dropped when no event of the compiled track has the same tick, kind, number (controller, key) and value.
- Counted with multiplicity: two equal base events and one equal compiled event leave one dropped.
- Order: program change, controller numbers ascending, pitch bend, channel pressure, pressure on keys ascending.
- Only tracks present in both songs by name whose base track is not locked.
