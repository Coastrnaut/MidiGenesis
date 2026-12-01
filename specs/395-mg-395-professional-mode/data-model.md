# Data model: MG-395

| Entity | Fields | Rules |
|---|---|---|
| Panel | dock object name, label, area (left/right/bottom), shellOnly | 21 entries, unique names |
| Default layout | workspace x level -> set of panels | Simple subset of Professional; Professional union = all panels |
| Saved layout | per-user `shell/layout/<ws>/<level>` = window state (version 392) | written by Save layout, removed by Reset layout; wrong version ignored |
| Level | simple / professional; per-user `shell/level` | view state only |
