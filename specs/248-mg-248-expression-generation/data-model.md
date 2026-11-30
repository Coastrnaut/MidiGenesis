# Data model: MG-248

- **Grid**: beat = ticksPerBeat(bar); h = beat / 2; >= 2 beats per bar; register span >= 12; <= 8192 half-beat steps.
- **Base line**: legato, notes of 1 or 2 half beats truncated at bar ends, rank walk +-2 reflected, velocity 80, articulation normal.
- **Maps**: ritardando w(x) = x / 2 + x^2 / 2; rubato w_r(x) = (1 + r) x (x <= 1/2), (1 + r) / 2 + (1 - r)(x - 1/2) otherwise, r in {0.1, 0.2, 0.3}; onset' = bar start + round(L w(u / L)).
- **Metric weight**: 3 bar line; 2 beat 3 of 4-beat or beat 4 of 6-beat bars; 1 other beats; 0 off-beat.
- **Crescendo**: phrases of 2 bars; velocity 56 + round(48 (t - ps) / (pe - ps)).
- **Accents**: 60 + 12 w + 12 peak.
- **Articulation**: bar legato when (bars - 1 - b) even: duration = slot, Legato; else duration = slot / 2, Staccato.
- **Ensemble**: second voice velocity 64, per beat, octave below the sounding line note if in register else lowest scale pitch; deviation +-beat / 16 per non-bar-line beat, shared.
- **Errors**: `expr.infeasible`, `expr.budget`, `expr.unknown_strategy`.
