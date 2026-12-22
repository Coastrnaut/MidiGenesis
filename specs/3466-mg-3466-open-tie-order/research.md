# Research: MG-3466

## R1 Stable sort or completed key
- Decision: stable where the input is the written order (motif prime order; the notes of a track in their stored order for
  the lab and the semantic descriptor); completed key where two lists are compared (suite label vs occurrence, round-trip
  original vs decompiled) or a list is reported whose input order is how it was gathered (originality rows: matches first,
  then runs).
- Rationale: MSVC and libstdc++ sort short ranges (up to 32 and 16 items) by insertion, which is stable, so a stable sort
  keeps today's bytes for every short list; only long lists with real ties can change, which is exactly the platform split
  being removed. A completed key in compared lists makes equal content compare equal.
- Alternatives: completed keys everywhere (would reorder short tied lists and move goldens with no gain).

## R2 Keys
- Originality rows: overlap desc, source, reference track, song track, then source position and reference line. One row per
  (source, line, song track) exists (a set in the builder), so the key is total.
- Suite notes: onset, pitch, duration, velocity: ties left are equal in every field (values).
- Round-trip sections: start bar, bars, type, energy, tension (every field). Chord pieces: start, duration, symbol, root,
  pitch classes, bass (every field).

## R3 Test reach
- Decision: the three internal helpers are declared in their module headers (pure functions, no new behaviour); the other
  four are reached through public functions. Each planted input has 40 tied items in an order that a by-key sort with an
  unstable algorithm would be free to change, and the expected result is written out in the test.

## R4 The review list
- Decision: the seven rows become `values`/`total` rows with the stated rule; the stable sorts are listed if the scan counts
  `std::stable_sort` (it is a standard sort whose result is fully specified: reason `total`, note "stable: ...").
