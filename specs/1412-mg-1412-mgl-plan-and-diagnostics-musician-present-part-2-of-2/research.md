# Research: plan values and conflict repairs

## What already worked (residual check)

- Decision: keep the declared-name completion (sections, tracks, themes, phrases, harmonies) and the fixed role list.
- Rationale: they work; `test_mgl_editor_support` covers them. Bar numbers, durations and role order were missing, and
  `mgl.parse.duplicate_item`, `mgl.arr.duplicate_override`, `mgl.motif.duplicate_name` and `mgl.harm.duplicate_modulation`
  had no repair.

## Reading the place from tokens

- Decision: read the lexer's tokens, not the parsed plan.
- Rationale: completion runs on half-written text that does not parse. The block around the caret is found by braces; its
  header word (SECTION, IN, PATCH, HARMONY) tells which bars count.
- Alternatives: the parser's document (absent while the plan has errors).

## Which bars

- Decision: SECTION and IN blocks count the section's own bars; PATCH its region; HARMONY its expanded bars; the top level
  the song. Bars that already carry the same kind of item in that block (a level, a MODULATE, a TEMPO, a METER) are left out,
  and the end of a range stops before the next such bar, because validation refuses a second one.

## Which durations

- Decision: plain, dotted and triplet values from 1/1 to 1/32 that are whole ticks at the plan's PPQ, sorted from long to
  short. PICKUP: shorter than the bar, no triplet. LENGTH: not past the end of the patch region or section.

## Repairs

- Decision: remove the later item (its `;` and its line when it is alone), or rename the later declaration; keep the first.
- Rationale: the clarification; the hint of every such code already says "remove" or "rename". Merging two IN blocks would
  change the first one too.
- Safety: a removal is offered only when the plan then reads with fewer syntax errors or none; otherwise no repair.
