# Contract: `mgl.lint` and `mgl.validate` agree on "not ok"

For any plan P that parses:

1. If `mgl.validate(P).ok` is false, then `mgl.lint(P).ok` is false.
2. For every diagnostic d in `mgl.validate(P).diagnostics` with severity error, `mgl.lint(P).findings` has a finding
   with rule = d.code, line = d.line and column = d.column (once).
3. If `mgl.validate(P).ok` is true, the `mgl.lint(P)` answer is the one the handler gave before this change.

For a plan that does not parse, or one over the size limit, the answer is unchanged.

`midigenesis_ws_mcp`: a second `--grant-merge` exits 2 with "--grant-merge given more than once"; a `--grant-merge`
naming an archived branch exits 2 with "--grant-merge: no branch 'NAME' in this workspace". In both cases nothing is
written on standard output and the server never serves.
