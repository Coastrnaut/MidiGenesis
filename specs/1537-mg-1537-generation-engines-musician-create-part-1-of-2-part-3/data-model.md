# Data Model: Melody generation keeps fixed anchor notes

| MelodyAnchor field | Type | Rule |
|---|---|---|
| start | Tick | inside [bar startBar, bar startBar + bars) |
| duration | Tick | > 0; start + duration <= end of the last bar |
| pitch | int | inside [low, high] |
| velocity | int | 1..127 (default 96) |

Anchors may be given in any order; they must not overlap.
