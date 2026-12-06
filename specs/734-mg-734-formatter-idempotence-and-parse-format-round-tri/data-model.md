# Data model: MG-734

- **PropertyCount**: set (songs | examples | generated), property (P1..P5), checked, held, failed, skipped, skip reasons.
- **Counterexample**: property, set, seed, input_sha256, statements_before, statements_after, text (canonical text of
  the minimised document; JSON when the text cannot be produced).
- **RoundtripReport**: counts, invalid inputs per set, counterexamples (sorted by set, property, input sha256).
