# Data model (MG-919)

- **ControlShape**: tempo_usec (int, default 500000), metre [num, den] (default [4, 4]), quarters (double, whole bars),
  bars (double).
- **Control**: kind (constant|arpeggio|random), seed (uint64), notes [(onset, pitch, duration, velocity)], SMF bytes
  (format 0, PPQ 480).
- **Perturbation**: kind (displace|transpose-top|jitter|swap), level (1..3; none for swap), strength (double), seed,
  moved (int), status (perturbed|not_applicable), notes.
- **SwapPair**: a and b {name, type, bars, start}; bar_ticks.
