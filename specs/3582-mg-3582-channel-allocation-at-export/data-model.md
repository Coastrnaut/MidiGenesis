# Data model: MG-3582

- **Track.sourcePort** int, -1 = none, else 0..255. **Track.sourceChannel** int, -1 = none, else 0..15. A route is both or neither; saved as `"source": {"port": p, "channel": c}` only when set; a saved route with a missing or out-of-range part is refused on read (`schema.range`).
- **ChannelPlanOptions**: maxPorts (>= 1, default 1); replaySourceRoutes (default false).
- **LaneRoute**: lane ID, track index, port (0-based), channel (0..15), shared (bool), replayed (bool).
- **ChannelPlan**: routes in song order; ports used; shares (text lines).
