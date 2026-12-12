# Data model: MG-1039
- **Meter entry (stems.json)**: tick, bar (1-based, new), numerator, denominator.
- **Tempo entry (stems.json)**: tick, us_per_quarter, bpm, bar (existing).
- **Bars line (oracle `--bars`)**: `bar <n> tick <t> us <microseconds>` per bar start up to the file end.
- **Expectation file**: bars lines, conductor lines, per-stem first note tick, stems.json meter bars, host note text.
