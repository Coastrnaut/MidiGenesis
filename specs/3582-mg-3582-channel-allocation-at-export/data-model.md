# Data model: MG-3582

- **Track.sourcePort** int, -1 = none, else >= 0. **Track.sourceChannel** int, -1 = none, else 0..15. Saved as `"source": {"port": p, "channel": c}` only when either is set.
- **ChannelPlanOptions**: maxPorts (>= 1, default 1); replaySourceRoutes (default false).
- **LaneRoute**: lane ID, track index, port (0-based), channel (0..15), shared (bool), replayed (bool).
- **ChannelPlan**: routes in song order; ports used; shares (text lines).
