# Contract: relative-register metrics (MG-1485)

Registry entries (metric catalogue, `metrics.catalog`, `studio metrics`, `analyze --all`), appended after the literature
family, version 1, family `relative_register`, kind descriptor, baseline false:

1. `pitch.relative_register_shift_jsd` - category Melody, target 0.0..0.3, scope section, confidence min(1, compared
   section pairs / 6), overlap "shared-input: pitch.register_shift_jsd".
2. `texture.relative_register_occupancy` - category Arrangement, target 0.0..0.75, scope song (pitched tracks, sounding
   time), confidence min(1, pitched notes / 64), overlap "shared-input: texture.register_occupancy".

Source: "original implementation; octave bands counted from the song's lowest pitched note (research ruling MG-1485,
2026-12-19)". Formula text names L, the drum exclusion and the scope "invariant under transposition within the MIDI
range, pitched lanes only".

Relation rows: transpose cell `relband_t` (invariant, 1e-9, cites `core.relative_register_metamorphic`); time shift,
bar shift, sub-beat shift, ordering, channel, respelling, crossover and velocity cells equal to the old ids' rows.

Unchanged: `pitch.register_shift_jsd`, `texture.register_occupancy` (entries, values, rows with `octband_t`).
Not read by: CHART families, lock rules, composite weight profiles.
