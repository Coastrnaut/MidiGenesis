# Contract: lane references (MG-3580)

| Reference | Song | Result |
|---|---|---|
| `Guitar` | one track named Guitar | that track |
| `Guitar` | tracks 4 and 9 named Guitar | `lane.ambiguous`: `two or more tracks are named 'Guitar': 'Guitar' (id 4), 'Guitar' (id 9); name it as id:<n>` |
| `id:9` | track 9 exists, no track is named `id:9` | track 9 |
| `id:9` | a track is named `id:9` | the track of that name |
| `id:09`, `id:+9`, `id:`, `id:x` | no such names | `lane.unknown` |
| `id:9` | two tracks hold ID 9 | `lane.unknown` (`the ID 9 is held by more than one track`) |
| `Nothing` | no such name | `lane.unknown` |

MCP codes: `evaluate.metrics` → `mcp.evaluate.ambiguous_track` / `mcp.evaluate.unknown_track`; `score.notes` → `mcp.inspect.ambiguous_track` / `mcp.inspect.unknown_track`; `evolve.search` → `mcp.evolve.ambiguous_track` (unknown gene tracks as before).

Lock refusals: `track 'Bass' (id 7) is locked (...)` and `note 12 of track 'Bass' (id 7) in bar 3 is locked` when the name is shared or empty; unchanged otherwise.
