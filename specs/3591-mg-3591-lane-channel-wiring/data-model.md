# Data model: MG-3591

- **ExportOptions**: `ports` (>= 1, default 1), `keepSourceRoutes` (default: true when any lane has a source route).
- **ExportReport**: `routes[]` (laneId, index, port, channel 1..16 shown, shared, replayed), `portsUsed`, `shares[]`,
  `sourceRoutesKept` (bool), `files[]` (names), `refusal` (code + lanes) when refused.
- **Track source route**: `sourcePort` (>= 0, -1 unknown), `sourceChannel` (0..15, -1 none); set on import only.
- **Lane reference**: `id:<n>` or a name; a name must match exactly one lane.
