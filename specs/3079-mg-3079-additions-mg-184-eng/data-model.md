# Data Model: MG-3079

- **Endpoint record** (existing): proto, pid, state, local, remote, class. Unchanged.
- **Listener** (derived, not stored): `state == "LISTEN"` or `proto` starts with `udp`.
- **Violation rule**: violation = (class != loopback) or (not allowLoopback) or (denyListeners and listener).
- **Watch record**: gains `deny_listeners: true` only when the rule is on (absent otherwise, so old reports stay identical).
- **mcp-listeners result**: three watched runs: `mcp` (rule on, must be ok), `planted` (seeded child, rule on, must have a
  listener violation), `contrast` (seeded child, rule off, must be ok), plus `client` (connect child, rule on, must be ok).
