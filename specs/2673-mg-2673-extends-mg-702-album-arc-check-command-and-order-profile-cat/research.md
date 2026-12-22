# Research: MG-2673

## R1 Where the suggestion is computed
- Decision: in `arcBaseline` (mg_core), as a remembered vector of album positions of the first order that reaches a
  new minimum score during the existing walk.
- Rationale: the walk already scores every compared order; recomputing in the CLI would duplicate the scoring loop.
  `arcBaselineToJson` does not emit it, so the core JSON, the MG-702 golden and every caller stay byte-identical.
- Alternatives: a separate core function re-walking the orders (duplicate work, risk of drift); emitting it in the core
  JSON (changes the golden).

## R2 Tie rule
- Decision: strict `<` when updating the best, so the first order in the walk wins. Exhaustive starts at the identity
  permutation (the album order), so an album already at the best score is its own suggestion.
- Rationale: deterministic and explainable; matches the clarification.

## R3 Flag shape
- Decision: boolean `suggest_order` parameter (`--suggest-order`), like `overwrite` in other album rows.
- Rationale: the studio parameter parser maps `--x-y` flags to `x_y` booleans from the schema.

## R4 Clean rerun
- Decision: the test builds a second project from the same import and the same fixture album file and compares
  `result.arc` and `result.suggestion` serialised with `string(JSON GET)` against the recorded file.
- Rationale: the album token is content-derived, but the comparison is limited to the two parts AC-2 names.
