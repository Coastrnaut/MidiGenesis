# Data model: MG-2558

- **Dense song**: 16 tracks "Track NN with a long descriptive name for scaling" (about 40+ characters), 64 notes each (32 bars, half 1/16 runs).
- **Boundary probe**: note A [t, t + 120), note B [t + 120, t + 240) (ticks at 480 per quarter), boundary logical x, device pixels d (scale 1.25), expected note per d: A when `(d + 0.5) / 1.25 < boundary` after the roll's own position rule, else B.
- **Naming finding**: rule (MG-529 rules plus `name.elided`), path, name.
