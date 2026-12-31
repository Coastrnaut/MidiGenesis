# Data model: MG-5403

No stored format changes.

| Name | Type | Meaning | Rule |
|---|---|---|---|
| `kMaxEarlyTicks` | `int`, 20 | the farthest that humanizing moves a note | the only place with this number |
| `IngestScope::earlyTicks` | `Tick`, default 0 | how early the first note of the scope may start | 0 = none, as today; set only by `windowScope` |

`windowPatch` gives each note of a track to one part:

1. Take all notes on one start and pitch together; the longest decides (MG-2166).
2. If it is early for a section that starts within the reach, it belongs to the first part of that section.
3. Otherwise it belongs to the part whose bars hold its start.
4. It is shortened at the end of the section it belongs to, and then counted.
