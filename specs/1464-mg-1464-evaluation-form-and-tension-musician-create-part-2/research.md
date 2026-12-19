# Research: MG-1464

## R1 Opt-in by form, not by a new engine parameter
- Decision: the plan is used only when song generation sees a sonata form and the part's engine is `af_sonata`.
- Rationale: a new parameter would change the strategy catalog, MCP schemas and generated references; a separate entry
  point keeps every recorded engine output (FR-004).
- Alternatives: a new engine id `af_sonata_form` (duplicates the engine in the catalog and the 250-strategy counts);
  passing section labels through FormCue (the per-section calls would still draw a new theme pair each time).

## R2 One stream for the theme pair
- Decision: `root.substream(<track name> + "#sonata")`, drawn once.
- Rationale: one theme pair for the whole song; other substreams (`<track>#<section>`) are not consumed, so other parts
  are unaffected.

## R3 Section roles
- Decision: the role table of spec FR-002; the dominant is +4 scale ranks (the engine's existing `transpose(s, 4)`);
  development reuses the engine's existing fragment sequence `4 - (i - start) % 4`.
- Rationale: the existing engine already expresses exposition / development / recapitulation that way, so the plan is
  its section-sized version.

## R4 Recognition
- Decision: the labels `theme1`, `theme2`, `development`, `recap_theme1`, `recap_theme2` must all be present.
- Rationale: the catalog's classical_sonata_allegro has them; no other catalog template has all five.
