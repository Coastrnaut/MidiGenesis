# Data Model: MG-2039

## SpanChordFit (per pitched, non-drum track with notes; score order)

| Field | Meaning |
|-------|---------|
| track, role | as the onset reading |
| notes | number of notes |
| coveredTicks | sounding ticks under some chord |
| chordToneTicks | covered ticks where the pitch is a chord tone of the chord then sounding |
| uncoveredTicks | sounding ticks with no chord |
| share | chordToneTicks / coveredTicks; empty when coveredTicks == 0 |

Rules: zero-length notes add nothing; drum tracks and channel-10 tracks are skipped; with no chord map every track is
entirely uncovered (the instrument shows null with the reason "no chord map").
