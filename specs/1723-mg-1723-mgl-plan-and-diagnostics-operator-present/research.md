# Research: MG-1723

- Decision: keep the lint line over the paired validation line. Rationale: it carries the fix and the MG-637 test
  `mgl.cli.directive_no_effect_lint` reads it. Alternative: keep the validation line (loses the fix text).
- Decision: one summary line in the `lint` form, last. Rationale: AC-1 asks for one summary; existing tests read
  `lint .* errors=0 warnings=0`. Alternative: the `ok` form with `lint_warnings=` (F8-18 suggestion); rejected because
  it keeps two counts a reader must add.
- Decision: tempo rounding by identical microseconds, at most 3 places. Rationale: MIDI stores whole microseconds, so
  any decimal mapping to the same value is exact; 3 places matches F4-16. Alternative: always print integers (loses
  real fractional tempos).
- Decision: written names only for plain motifs. Rationale: a transposed or interval theme has no written name for its
  notes; spelling from the key is a separate change (F4-16, decompile spelling) left out of scope.
