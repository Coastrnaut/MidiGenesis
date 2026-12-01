# Data model: MG-434 Track lanes

| Entity | Fields | Rules |
|---|---|---|
| Lane style | `roll::TrackStyle` (color, pattern, label, custom, customRejected) | `laneStyle(p, id, theme, layers)` = `trackStyle(p, id, theme, layers ? layers->find(id) : nullptr)` |
| Column span | [a, b) | a = vp.firstTickAtX(x), b = max(a + 1, vp.firstTickAtX(x + 1)) |
| Density strip | counts[width], max | counts[x] = number of the track's scene notes with start < b and end > a |
| Lane cues | badges ("M", "S", "L" in that order, space-separated), description, silencedBySolo | silencedBySolo = anySolo && !solo; description = "<name>, track <id>: <n> notes in <c> clips" + ", muted" + ", solo" + ", locked" + ", silent (another track is soloed)" |
| SharedSelection | tracks (sorted unique), active (0 = none), serial | active, when non-zero, is in tracks; every effective change increments serial once and notifies each listener once; no-ops do not notify |

## Operations

| Operation | Effect |
|---|---|
| selectTrack(id, additive) | additive=false: tracks = {id}; additive=true: tracks += id; active = id (id 0 clears) |
| setActiveTrack(id) | id must be 0 or in tracks, else returns false and nothing changes |
| clearTracks() | tracks = {}, active = 0 |
| reconcile(timeline) | drops IDs not present as lanes; active becomes 0 if dropped |
| syncActiveLayer(sel, layers) | layers.setActive(sel.active()); returns its Status unchanged |

## Layout additions

Lane i occupies y in [lanesY + i x laneHeight, + laneHeight). Header x < headerWidth; canvas x >= headerWidth.
Clip block rectangle: same x rule as markers (x1 = max(x0 + 1, x(end))), y + 2, height laneHeight - 4.
