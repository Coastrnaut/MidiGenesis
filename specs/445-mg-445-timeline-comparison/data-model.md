# Data model: MG-445 Timeline comparison

No schema change; read model only (types in contracts/timeline-compare.md).

- Tracks matched by stable id (before order, then after-only); presence both / before only / after only; settings
  changed when name, role, channel, program, mute, solo or lock differ.
- Notes matched by stable id within a matched track: only after = added (after onset bar), only before = removed
  (before onset bar), both but unequal = changed (after onset bar), equal = unchanged.
- Cell spans: the after version's sections in start-bar order with gaps as "bars a-b", up to max(before, after) bars;
  bars beyond are a trailing range.
- Sections matched by label: removed, added, moved (same length, new start), resized, energy, type, lock changes.
- Chords: multiset difference by (start, duration, symbol, roman, root, bass); key and key changes; tempo map
  (tick, micros); metre map (bar, numerator, denominator).
- identical() = both song fingerprints equal.
- Version reference: "rev_..." read with snapshotAt, anything else as a branch head; label "<branch> @ <token>" or
  "version <id> @ <token>".
