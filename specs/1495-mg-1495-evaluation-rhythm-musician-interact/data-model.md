# Data model: MG-1495

- **Accent pattern** (internal): key (track index, meter numerator, meter denominator, position) -> mean velocity.
  Position = floor(tick in bar / (ppq / 4)); positions per bar S = ticksPerBar / (ppq / 4) (at least 1).
- **AccentShiftCopy**: `song` (Composition, the shifted copy), `shift` (int, as asked), `changed` (notes whose velocity
  differs from the written one).
- **AccentAudition**: the copy fields plus `audio` (audio::Buffer).
- Velocity rule: v' = clamp(lround(v + P(s') - P(s)), 1, 127) with s' = (s - shift) mod S (non-negative), only when
  the track has notes at s' in that meter; otherwise v' = v.
