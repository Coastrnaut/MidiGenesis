# Data model: reprise marks

- **RepriseMark**: `from` (track id), `from_part` (song track name, 1..64 bytes), `from_bars` [first, last] (1..2048,
  first <= last), `to`, `to_part`, `to_bars`, `note` (optional, <= 200 bytes). Album: at most 16, no two equal.
- The order of the two passages has no meaning: the same two passages turned round are the same mark.
- **Mark result** (in `album duplicates`): `number` (1-based), the mark, `status` honoured | not_in_notes |
  too_short | not_covering | unused | stale, `reason`, `passages` (groups of both sides, value and limit per representation for the marked passages compared alone;
  value null below 8 groups),
  `covered` (the flags lifted, honoured only; `few_groups_left` and `with_other_marks` when they apply), `located` (flagged span references, not_in_notes only).
