# Research: `studio mgl ablate` and `studio plan set` (MG-918)

- **D1 Text rewrite, not the compiler.** Decision: reproduce E02/E03 as text operations (statements, clauses, regex
  patterns copied verbatim). Rationale: E02 ablates plans that may not compile and records the compile result later;
  a compiler round trip would reformat. Alternative: MGL AST rewrite and canonical print, rejected (not byte-identical).
- **D2 Regex dialect.** Decision: std::regex ECMAScript with `\s` and `\w`, applied to ASCII; Python `re` on str also
  matches Unicode whitespace and letters. Rationale: development plans are ASCII in their keywords; non-ASCII bytes are
  kept verbatim. Known difference: a non-ASCII letter inside a section name matched by `\S+` behaves the same (non-space),
  only `\w` (TYPE) could differ, and TYPE values are keywords.
- **D3 Python formatting.** Decision: `:g` through std::to_chars general precision 6 with Python's exponent form
  (`1e-05`), `:.2f` through std::to_chars fixed 2 (correctly rounded on the binary value, as Python), round() half to
  even through nearbyint under the default rounding mode.
- **D4 Status and kind names.** Decision: ledger names (`ablated`/`not_applicable`; `no-theme`, `no-register`); the
  migration maps them to E02's (`not_ablatable`; `theme`, `register`).
- **D5 Probe opt-in.** Decision: `--probe` adds edit_plan's probe line; without it the line is omitted, so plan set is a
  plain edit for other users. E03's migration always passes `--probe`.
- **D6 Oracle.** Decision: a scratch script imports e02/e03 analysis.py from the unchanged tree, runs the functions on
  the D/S/P plans and writes expected texts (pinned by sha256 and committed); CTest never runs Python.
