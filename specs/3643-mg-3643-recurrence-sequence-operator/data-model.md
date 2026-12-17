# Data model: MG-3643

- **Cell**: 5 scale-degree offsets d0=0, d1..d4 (consecutive offsets differ by 1..4 degrees, signed). Valid when its first
  realisation has no zero semitone interval and exactly `variety` distinct |interval| sizes. Drawn from the seed
  (up to 64 draws, then a fixed fallback table per variety).
- **Statement**: (phrase index p, position k in 0..statements-1, start degree s_k = base + dir*seq_step*k, realisation
  exact|tonal, 5 notes). Rhythm: four notes of span/8, one of span/2, span = statement_beats beats. Velocity 90 then 80.
- **Phrase**: `statements` statements; base degree centres the phrase's tonal realisation in [low, high].
- **Dev fixture**: file `tests/catalog/seq_recurrence/<name>.notes`, one note per line `start duration pitch velocity`;
  context = catalogue fixture context (D minor, 128 bpm, i-VI-III-VII), window bars 4..7 (0-based, i.e. bars 5..8).
