# Data model: MG-151

| Entity | Fields | Rules |
|---|---|---|
| `MeterSegment` | `startBar` (MGL bar ≥ 1), `numerator`, `denominator`, `startTick`, `ticksPerBar`, `ticksPerBeat` | ordered by bar, strictly increasing |
| `TempoPoint` | `tick`, `microsPerQuarter` | strictly increasing ticks; first at 0 |
| `MusicalTimeline` | `ppq`, `pickupTicks` (0 = none), `segments`, `tempos`, `endBar` (optional) | built only from a timing-valid plan |
| `TimelineResult` | `timeline` (optional), `diagnostics` | timeline present iff no errors |

Limits: bar ≤ 1,000,000; PPQ 24..9600 (invalid PPQ → `mgl.time.ppq`); meter denominator must divide 4·PPQ.
