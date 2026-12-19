# Data Model: MG-3747

- **Sound program** (per SOUND line with a program): target (lane code or KIT), program 0..127, source line. The
  last line per target wins.
- **Lane program** (per exported track): the program written at tick 0 and its source: `lane` (LANE line), `sound`
  (own SOUND line) or `kit` (SOUND KIT, drum lanes); none when no source applies.
- **Shared-channel warning**: channel 1..16, two track names, their two programs (first pair in track order with
  different programs).
