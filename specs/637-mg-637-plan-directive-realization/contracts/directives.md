# Contract: MGL plan directives (MG-637)

Header `include/midigenesis/mgl/directives.h`, mg_core (no Qt, no I/O, deterministic).

## Realizations
- `applyEnergyRamp(notes, s0, s1, e0, e1)`: for each note, e = e0 + (e1-e0)(start-s0)/(s1-s0) (clamped 0..1),
  velocity = clamp(round(v * (0.6+0.4e) / (0.6+0.4e0)), 1, 127). No-op when e0 == e1 or s1 <= s0.
- `applyVariation(notes, v, percussive, chords, key, low, high, rng)`: v <= 0 no-op. Percussive: every note velocity +=
  rng.range(-r, r), r = round(20 v), clamped 1..127. Pitched: k = round(0.5 v n) notes chosen by seeded shuffle of
  indices (n = notes in the cell); each moves to the nearest pitch p' != p, |p'-p| <= 7, low <= p' <= high, that is a
  chord tone of the chord at its start (scale tone of `key` when none), direction preference by rng coin; no candidate
  or same-start same-pitch duplicate: unchanged. Order and timing unchanged.
- `developStatement(items, d, k, key)`: k even (0-based) and d != sequential: unchanged. Odd k: inversion (diatonic
  mirror around the first pitched item), retrograde (reverse items), retrograde_inversion, augmentation (length x2),
  diminution (length / 2, floor, >= 1), fragmentation (first ceil(n/2) items). sequential: every statement moved by
  (k mod 3) scale steps (chromatic offsets kept). Pitches folded into 0..127. none / unknown: unchanged.

## Compiler
Applies VARIATION to engine cells after DENSITY, DEVELOPMENT per theme statement, then FOLLOW HARMONY, then the ENERGY
ramp on every cell of a section with ENERGY a TO b. Locked base material is never changed. Plans without these
directives compile byte-identically.

## No-effect analysis
`directiveNoEffectDiagnostics(doc, arrangement, motifs, timeline)` returns warnings `mgl.compile.no_effect`:
- section ENERGY a TO a;
- track/override VARIATION 0; VARIATION whose cells (that track's active cells, or the IN section's cell) are not engine cells or are muted;
- theme DEVELOPMENT NONE; DEVELOPMENT on a theme no engine-less active cell plays; DEVELOPMENT where every such cell's section holds at most one statement;
- every HARMONY with VOICING; every HARMONY with CADENCE goals.
Used by compile and preview (validate, studio MGL editor, MCP validate). Lint rule `lint.directive.no_effect` (warning) carries the same message/hint.
