# Data model: MG-396

| Entity | Fields | Rules |
|---|---|---|
| Transport readout | state, owner, position (bar.beat.tick), tick, tempo ("120 BPM"), key ("D minor"), meter ("6/8"), loop ("Loop off" / "Loop a - b"), stale | derived from (song, transport snapshot); never stored |
| Loop range | start, end seconds | selection (begin < end) else whole song rounded up to whole bars; empty song refused |
