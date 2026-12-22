# Data Model: MG-1687

## Kick declaration
- `metadata["analysis.kick_keys"]`: text, comma-separated whole numbers 0..127, spaces around items allowed. Invalid
  (empty item, non-digit, out of range): the whole declaration is ignored; the explanation says "analysis.kick_keys
  ignored (not a list of keys 0..127)".

## Kick rule (per drum track; drum track = role drums or percussion, or channel index 9)
1. kick-named: a lower-case word of the track name or group is "kick" or "kicks" -> every note of positive duration.
2. else declared keys valid -> notes on those keys.
3. else -> notes on keys 35 and 36.
Non-drum tracks give no kicks.

## groove.kick_bass_alignment_v2
- Same as v1 (K, B, tol = ppq/8, raw, confidence min(1, (|K|+|B|)/64), target 0.4..0.9, descriptor) with K from the kick
  rule. Explanation suffix: "(kicks: kick-named tracks | declared keys k1,k2 | GM 35/36)".
- Version 2, family versioned, category rhythm, overlap "shared-input: groove.kick_bass_alignment".

## KickBassRelationship (version 2)
- Same fields; the kick track's kicks come from the kick rule applied to that one track (a non-drum kick track uses the
  declared keys, else 35/36, so a caller choosing the track keeps control).
