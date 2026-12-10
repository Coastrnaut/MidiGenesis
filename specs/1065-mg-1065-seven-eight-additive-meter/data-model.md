# Data model: MG-1065

- **AdditiveDrumSpec**: `groups` (positive ints), `unit` ticks (> 0), `startBar` >= 0, `bars` >= 1.
- Output notes: kick 36 (110 bar start / 96 group start), snare 38 (100, last group start), hat 42 (84 group start /
  66 other unit), duration min(60, unit).
- **Accent groove**: groups, unit, accent 0..64 (default 24).
