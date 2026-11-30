# Research: MG-164 MGL coverage

## R-164-1 Counting rule
- **Decision**: one entry per canonical JSON identity (pointer pattern, plus `=value` for enumerated values and notation
  variants); enumerated fields count their values; aliases listed, never counted; only compiled or validated entries count.
- **Rationale**: the acceptance forbids counting aliases; counting values gives each distinct semantic its own row; excluding
  recorded-only constructs avoids claiming coverage that does not change the music.
- **Alternatives**: counting keywords (53) — mixes syntax with meaning; counting schema properties only — misses enumerated
  semantics.

## R-164-2 Which recorded constructs to realize
- **Decision**: phrases on tracks and DENSITY. Not VARIATION, DEVELOPMENT, VOICING, FOLLOW, ENERGY..TO: the historical
  compile oracle (tests/fixtures/mgl/compile/reference.mgl: VARIATION 0.35, DEVELOPMENT SEQUENTIAL on a theme track, FOLLOW)
  pins their current output.
- **Density algorithm**: evenly spread selection `floor((i+1)d) > floor(id)` (Bresenham-style decimation) — deterministic,
  seed-independent, keeps the time distribution; standard technique, no novelty claimed.

## R-164-3 Conformance evidence
- **Decision**: per id, a minimal original plan; assertions by realization class (score effect, unrealized note, diagnostic).

Provenance: catalogs and decimation are standard; nothing novel claimed. All plans are original.
