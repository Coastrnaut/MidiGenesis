# Contract: recorded-only constructs (MG-1401)

- Every row of data-model.md is produced by compile, by preview (`mgl validate`, studio editor, MCP validate) and, as
  `lint.directive.no_effect`, by the plan lint, with the same message, path and hint.
- Messages name the track (and section for IN blocks) or phrase and the statement, and end with the reason in
  parentheses; hints say how to make it act or to remove it.
- `mgl.compile.unrealized` is emitted only for GENRE.
- Compiled compositions are byte-identical to before for every plan.
- Exit codes are unchanged (warnings never refuse).
