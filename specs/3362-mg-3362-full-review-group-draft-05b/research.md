# Research: MG-3362

## R1. Where the sweep lives
- Decision: the orchestration module (mg_core), beside the other offline harnesses.
- Rationale: it calls ai (plan), generators (compose) and analysis (spearman), and all three are mg_core modules.
- Alternatives: analysis, which would then depend on ai and generators. Rejected.

## R2. Target observable
- Decision: mean note velocity, with a positive sign, for both shipped controls. Notes per bar is reported beside it.
- Rationale: section energy feeds energy_velocity and scaleSectionVelocity (song.h:258-263), so velocity is the effect the
  code promises. It is the smallest testable reading of "its target metric".
- Alternatives: a registered metric (for example expression.velocity_range). That needs a research or owner ruling under
  decision 325, so it is left open.

## R3. Seeds and presets
- Decision: seeds 20261203..20261210, and the presets techno, synthwave and jazz (three different style families from
  genrePresets()).
- Rationale: the project's seed base (level_summary.h kSeeds). Fixed lists keep the report byte-identical.

## R4. Shuffled-setting fixture
- Decision: a fixed derangement (i -> (i + 2) mod 5) applied when scoring, not a random shuffle.
- Rationale: deterministic, and for a monotone response it gives rho = -0.5 on 5 points (d squared sums to 30), well below 0.8.

## R5. Risk: clamping
- Complexity is clamped to 0..1 after the shift, so loud sections saturate at 0.75 and 1. The ties lower rho but keep it
  monotone. If Complexity measures `weak` on the shipped design, that is a product finding: it goes to research with the
  report, and the case is not weakened to pass.
