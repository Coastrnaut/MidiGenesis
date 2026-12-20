# Research: MG-2394

## R1 Where the "template preview" is
- Decision: the MG-442 arrangement template adaptation text (`TemplateAdaptation::text()`), shown by the arrangement
  template panel. The MG-244 forms reach writers as the catalogue templates classical_rondo, classical_theme_variations,
  exp_arch_palindrome, classical_sonata_allegro and classical_passacaglia.
- Alternatives: the composer template preview (composer/templates.h; rejected: not form templates).

## R2 What "kept preset" means
- Decision: the song's metadata `preset` survives into the alternative (already true: the result starts as a copy of
  the song, and only `mgl.plan` is removed) and the preview now says so, with key, tempo, metre and instruments.
- Rationale: the writer's question is whether choosing a classical form discards the song's sound; the preview answers it.

## R3 Formatting
- Decision: key = sharp note name + stored scale name; tempo = round(60e6 / micros at tick 0); metre of bar 0; tracks =
  number of tracks. Preset "none" when absent or empty.
