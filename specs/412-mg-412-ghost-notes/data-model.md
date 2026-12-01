# Data model: MG-412 Ghost notes

| Entity | Fields | Rules |
|---|---|---|
| RenderTheme ghost options | `dimGhosts` (bool, default true), `ghostAlpha` (uint8, default 96) | effective alpha = dim ? max(ghostAlpha, 48) : 255; view-only, never persisted by this feature |
| HitCandidate | noteId, trackId, part, editable, `context` (new) | context = note from a non-active layer; context implies editable = false |
| HitPolicy | ActiveTrackOnly (focus), AllEditable (explicit multi-track), Inspect (new) | Inspect: all visible layers, active first then front to back |
| DrawLayer | + GhostEdge after Ghost | outline-only rects of ghost notes, noteId set, not counted as drawn-note identities |
