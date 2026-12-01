# Data model: MG-441 Energy curve

No schema change. Transient types are listed in plan.md.

Rules:
- Bars: 0 up to max(evaluation view bars, end bar of the last section).
- Intended target for bar b: `sections[i].energy` of the first section i (in song order) with startBar <= b < startBar + bars. If several sections cover the bar, `overlap = true`.
- Measured value for bar b: `buildEvaluationView(song).energy[b].value` when at least one note starts in bar b; otherwise nullopt ("no material"). MG-276 itself reports 0.0 for such bars, and so do bars beyond the evaluation range.
- Section mean: the mean of the measured values over the section's bars that have a value. If no bar has a value, it is nullopt. The difference is mean minus target.
- `setEnergyTarget`: the value v must satisfy 0 <= v <= 1 and be finite, otherwise `energy.bad_value`. It is stored as round(v*100)/100. A locked section returns `energy.locked`. If the stored value equals the current one, the result is `energy.no_change`. An unknown index returns `energy.bad_section`.
- `requestEnergyGeneration`: returns the section's [startBar, startBar+bars) bars, its target and the song fingerprint. It never mutates anything.
