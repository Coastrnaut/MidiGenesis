# Data model: reprise marks

- **RepriseMark**: `from` (track id), `from_part` (song track name, 1..64 bytes), `from_bars` [first, last] (1..2048,
  first <= last), `to`, `to_part`, `to_bars`, `note` (optional, <= 200 bytes). Album: at most 16, no two equal.
- **Mark result** (in `album duplicates`): `number` (1-based), the mark, `status` honoured | not_in_notes | unused |
  stale, `reason`, `passages` (value and threshold per representation for the marked passages compared alone),
  `covered` (the flags lifted, honoured only), `located` (flagged span references, not_in_notes only).
