# Research: MG-2348

- Decision: hint only, no automatic fix. Rationale: a fix changes the offered-fix lists tested by MG-2708
  (`mgl.fix_safety`, `mgl.fix_corpus_unharmed`). Alternative: add `mgl.lex.non_ascii` to `fixedCodes()` (later id).
- Decision: sharp, flat, natural only. Rationale: chord symbols accept one accidental; a `##` hint could mislead.
- Decision: name the chain start from `path_`. Rationale: the stack already exists for cycle reports (MG-881).
- Decision: keep the code `mgl.motif.too_deep` and the limit 64. Rationale: diagnostics keep a stable code; old plans
  keep their outcome.
