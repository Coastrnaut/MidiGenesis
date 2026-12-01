# Data model: MG-451

**PlanCard** (computed, never stored): source (accepted | detached | preview), detach reason, title, key ("D minor"),
tempos [(bar, bpm)], meters [(bar, numerator/denominator)], sections [name, type?, start bar, bars, energy?, energyTo?,
harmony name, chord text per bar (<= 64) and count of further bars], themes [name, from?, motif length, development?,
transforms], tracks [name, instrument?, role?, engine?, theme?], total bars, estimated seconds?, lines (plain language),
advanced text (canonical MGL).

Duration rule: for bar b = 1..total, quarters(b) = 4 x numerator / denominator of the meter whose start bar is the
latest <= b; seconds += quarters(b) x 60 / bpm of the tempo whose bar is the latest <= b (a tempo without a position is
bar 1).

Chord rule: harmony = section.harmony, else the harmony named "main" when it exists, else none; the harmony's bars are
expanded with repeat groups unrolled; every section lists harmony bars from the harmony's first bar for section.bars
bars, cycling when the harmony is shorter (at most 64 listed, the rest counted).
