# Contract: `form.structureness_short`, `form.structureness_mid`, `form.structureness_long`

Surfaces: `evaluate.metrics` (MCP; also `family: "literature"` filter), `metrics.catalog` (MCP), registry JSON
`docs/metrics/metric-registry.json`, catalog markdown `docs/lab/reference/metrics/metric-catalog.md`, studio and CLI
metric listings (all from the registry).

Definition: 1. Bars: starts barToTick(b) for b = 0.. while start < song end (last pitched note end), capped at 256 bars. 2. Profile[b][pc] = overlap ticks of pitched non-drum notes in bar b. 3. S[i][j] = cosine (0 when a norm is 0). 4. For each scale (lo, hi): if N < 2*lo unknown. For l in lo..min(hi, N/2), s in 0..N-l: candidates t (t+l <= N, |t-s| >= l) with sim = mean_i S[s+i][t+i]; sort by sim desc, t asc; accept sim >= 0.75 when not overlapping s-block or accepted ones. k accepted: score = mean sim, cov = k*l/N, fit = 2*score*cov/(score+cov). SI = max fit (ties: first found); raw = normalized = SI; confidence = min(1, N/32).

Unknown values carry `unknown: true`, value omitted, explanation `unknown: <reason>`.
Known values: raw in the units of the registry entry, normalized in 0..1, confidence in 0..1.
