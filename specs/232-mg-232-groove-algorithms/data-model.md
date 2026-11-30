# Data model: MG-232

- **Reference pattern**: notes (start, duration, pitch, velocity) in two layers; layer = register half.
- **Groove approach**: id, amount in [0, 1], seeded stream; output = input notes in input order (pitch, duration kept;
  start moved by at most B = floor(amount x pulse / 3), clamped to the span; velocity changed only by accent
  redistribution) followed by added ghost notes (velocity 32..40, duration pulse / 3).
- **Errors**: `groove.infeasible`, `groove.invalid_amount`, `groove.unknown_strategy`.