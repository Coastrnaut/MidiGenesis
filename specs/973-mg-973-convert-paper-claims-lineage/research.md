# Research: MG-973

## R1 Subject commands
- Decision: `mg_evidence claims holm|table` (MG-911), `tables render`, `tables drift` (MG-911), `lineage
  write|query|check` (MG-910), `results check`, `cards check` (MG-912).

## R2 T3 exact copy
- Decision: each of the 55 sites is copied with the same condition, constants, tolerance (1e-12), reason/messages and
  expected values; `abs(a - b) <= 1e-12` comparisons keep the same operands; the reference Holm is ported with the
  same ordering rule; map rows all `exact`. Exactness check at review: a side-by-side table in each map (old
  expression, new expression).

## R3 Residual Holm-count file
- Decision: verbatim copy of the old block (patch `evidence.stats.holm`, call `evidence.family_table(root)`, expect
  sorted calls [3, 3, 6]), with the planted root built by the C++ test and passed as an argument; on `AttributeError`
  or a missing function it prints `FAIL residual: evidence.family_table not found` and exits 1.

## R4 Drift study port
- Decision: port fixture_lines, regions, numeral_spots, column_cells, plant, benign and study with identical iteration
  orders (sorted sets become sorted vectors with Python's string ordering, i.e. code-point order) and PyRandom; the
  manuscript copy is read-only; counts compared with report-golden.json via canonical JSON.
- Risk: Python `float(tok) +/- n/100` formatting with f-strings: reproduced with decimal_text on the token string
  (exact decimal arithmetic), since tokens are short decimals.

## R5 Verdict drivers
- Decision: cmake -P drivers; planted inputs written from string constants at run time (no committed planted repo
  copies); each prints `r6_results_registry: OK` / `r6_validity_summary: OK` / `r6_validity_cards_cite_results: OK`
  only when every planted input failed and the repository check was ok.
- Note: the old `results test` self-test cases are listed in evidence.py `results_self_test`; implement copies their
  inputs and expected failure reasons into the driver (map rows `equivalent`: planted case now judged by
  `mg_evidence results check`).
