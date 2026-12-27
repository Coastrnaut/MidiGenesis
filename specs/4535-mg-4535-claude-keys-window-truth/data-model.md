# Data model: MG-4535

- **Governance facts**: ring empty (bool); combined cap, spent, reserved, remaining (micros, for the ring's lanes); active label; stop date and whether it is
  past at `now`. Rendered into one translatable sentence plus the studio-budget sentence.
- **Import row** (JSON): `line` (int), `label` (string), `cap_usd` (number). The `masked` field is removed. Refused: `line`, `code`. Skipped: `line`,
  `duplicate_of`.
