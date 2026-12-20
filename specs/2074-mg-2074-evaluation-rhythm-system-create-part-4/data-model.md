# Data Model: MG-2074

- Beat grouping: list of positive group lengths in denominator units; sum = bar numerator.
- Group starts (ticks in bar): 0, g1 x u, (g1 + g2) x u, ... with u = ticksPerBar / numerator.
- rhythm.accent_alignment_v2: raw = clamp01(0.5 + (mean strong velocity - mean weak velocity) / 64); normalized = raw;
  units "velocity balance (0.5 = none)"; unknown with fewer than four onsets or no onset on one side; confidence as the
  old id.
