# Data model: MG-920

- **SmfView** {format, ppq, notes: [SmfNote], metres: [Metre]}; SmfNote {track, onset, pitch, duration, velocity,
  channel}, ordered as a tuple; Metre {tick, numerator, denominator (power of two)}, ordered set.
- **Bar vectors**: rows = max onset // bar + 1; 16 doubles per row; bar = ppq * 4 * num // den of the first metre.
- **FormSegmentation** {bars >= 0, starts: ascending ints with starts[0] = 0 (empty when bars = 0), labels: one per
  start, labels[0] = 0, each label <= max previous + 1}.
- **FormScore** {count_ok, order_ok, score in {0, 0.5, 1}}.
- **Result** (mg.form_score/1): see contracts/form-score-cli.md.
- Validation: --target empty token refused; input must be .mid/.midi, <= 16 MiB, start with MThd, no truncated event.
