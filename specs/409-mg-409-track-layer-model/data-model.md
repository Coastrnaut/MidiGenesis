# Data Model: MG-409 Track layer model

| Entity | Fields | Rules |
|---|---|---|
| TrackLayer | trackId (StableId > 0), visible (bool, default true), editable (bool, default true), color (optional "#RRGGBB") | colour matches `^#[0-9A-Fa-f]{6}$` |
| TrackLayerModel | layers (display order, top first), active (StableId, 0 = none) | IDs unique; active is 0 or a visible layer; at most 4,096 layers |

## Operations and state transitions

| Operation | Effect | Errors |
|---|---|---|
| fromSong / reconcile(song) | keep known IDs (order and flags), append new IDs (visible, editable), drop missing; active kept if still present and visible, else next visible editable, else 0 | `pianoroll.duplicate_track_id` (model unchanged) |
| setVisible(id, v) | flag; hiding the active layer moves active to the next visible editable layer after it (wrapping) or 0 | `pianoroll.unknown_track` |
| setEditable(id, e) | flag | `pianoroll.unknown_track` |
| setActive(id) | id 0 clears; else must exist and be visible | `pianoroll.unknown_track`, `pianoroll.layer_hidden` |
| move(id, index) | moves to clamped index; relative order of others kept | `pianoroll.unknown_track` |
| setColor(id, optional) | set/clear override | `pianoroll.unknown_track`, `pianoroll.color_malformed` |
| renderOrder() | MG-407 LayerOrder in display order with active | none |

## Document (version 1)

```json
{"kind": "mg.trackLayers", "version": 1, "active": 12,
 "layers": [{"track": 12, "visible": true, "editable": true, "color": "#0055BB"}, {"track": 31, "visible": false, "editable": true}]}
```

Load errors: `pianoroll.layers_version` (version > 1), `pianoroll.layers_malformed` (wrong kind, missing/ill-typed
fields, duplicate or non-positive IDs, bad colour, active not a visible layer, more than 4,096 layers). Unknown
extra fields are ignored.
