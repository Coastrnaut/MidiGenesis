# Data Model: Record with a count-in

| Entity | Fields |
|--------|--------|
| CountInSettings | bars 0..2 (default 1), drums (default false) |
| CountInPlan | click: Composition (one track "Count-in", channel 9 zero-based, playback only); lengthMs; beats; bars |

Rules: lengthMs = tickToSeconds(record tick + bars x ticksPerBar) - tickToSeconds(record tick), computed on a copy of
the tempo map shifted to the record position; beats per bar = meter numerator at the record bar; bars 0 gives an empty
plan and lengthMs 0.
