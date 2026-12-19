# Data model: MG-3714

- **ImportOptions**: dialect (funk default), maxChartBytes (16 MiB).
- **Part**: channel 0..15, drum (channel == 9), program (optional, in effect at the first note), notes, lanes (codes).
- **SourceNote**: pitch, onset, duration (source ticks), velocity 1..127, track.
- **Loss**: code, count, first track (0-based, -1 for whole file), first tick (source PPQ).
- **Refusal**: code, message, track, tick.
- **ImportResult**: chart text (empty on refusal), report JSON (`mg.chart.import/1`), refusal (optional).
- **LaneMidi** (ChartDocument): lane code -> channel 0..15, optional program; **BuiltLane.program** optional.

Report fields: schema, source_sha256, source_format, source_ppq, dialect, parts[{channel (1..16), program|null, drum,
notes, lanes[]}], tempos, metres, losses[{code,count,track,tick}], refusal{code,message,track,tick}|absent,
chart_sha256|absent, chart_bytes.
