# Data model: MG-894

- **Section energy** (existing, mgl::Section): `energy` a in 0..1 (optional), `energy_to` b in 0..1 (optional, needs a).
  Realised per arrangement cell as `energyStart` = a, `energyEnd` = b or a.
- **Energy factor** (new rule): f(e) = (0.6 + 0.4 e) / 0.8 for e = clamp(a + (b - a) t, 0, 1),
  t = clamp((note.start - s0) / (s1 - s0), 0, 1); f(0) = 0.75, f(0.5) = 1, f(1) = 1.25.
- **Note velocity** (existing): v' = clamp(lround(v x f(e)), 1, 127); start, duration, pitch, channel unchanged.
- **Hash change table** (implementation-notes.md): rows {file, kind (determinism pin | behaviour pin | golden),
  old, new, note "MG-894: section ENERGY velocity factor"}.
- No state transitions; no persistence format change.
