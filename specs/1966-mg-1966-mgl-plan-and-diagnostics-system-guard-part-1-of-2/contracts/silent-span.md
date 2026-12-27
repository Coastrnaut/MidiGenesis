# Contract: song.silent_span (MG-1966 AC-1)

- Spans: bars 1-8, 9-16, ... of the composition's bar map (pickup excluded), full groups only.
- Silent: no note of any track starts inside the span (held notes do not count).
- Output: one SongFlag per silent span, `countsApart=false`; never changes a success count, an exit code or a refusal.
- Shown wherever song flags are shown today (text "song.silent_span: bars 9-16: no note starts on any track").
- `songFlagsSchema()` description names the new hint; maxItems becomes 129 (four bounded codes plus one summary each).
- Stored flags without this code read unchanged.
- Test: `mgl.silent_span`.
