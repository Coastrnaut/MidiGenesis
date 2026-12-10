# Data model: MG-1056

- **HookRequest**: count (1..3), bars (2..4), startBar (>= 0), key, chords, timeMap, seed, low/high (default 60..78;
  span 12..36, 0..127).
- **HookCandidate**: index, engine, seed, notes, findings (MG-1054), valid, rejection (code + text).
- **HookSet**: requested, produced, rejected, candidates (valid ones, in slot order), rejectedCandidates, kept
  (optional index; none = -1 with `kept_none` true).
- Errors: `hooks.count`, `hooks.bars`, `hooks.range`, `hooks.start`, `hooks.keep` (index out of range).
