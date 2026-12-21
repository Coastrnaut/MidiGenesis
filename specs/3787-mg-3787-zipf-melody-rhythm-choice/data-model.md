# Data model: MG-3787

- **rhythm** (engine parameter of `zipf_melody`): whole number 0..2, default 0, opt-in.
  - 0: every note 240 ticks (today).
  - 1: 64 note values drawn by Zipf (exponent 1) over [beat/2, beat, beat/4, 3*beat/2, 2*beat], used in turn.
  - 2: [beat, beat/2] in turn.
- **Onset-interval histogram**: map from interval (ticks between consecutive note starts) to count.
