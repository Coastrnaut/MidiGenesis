# Data model: RP-242

- **Findings row** (input, read-only): `row_key reader source_path lines summary subtype rationale reopen_if
  analysis_question would_change_if` in `docs/lab/paper/findings/RP-242.tsv`. Key: row_key, unique.
- **Outcome line** (output): `row_key outcome evidence note` in `docs/lab/paper/findings/RP-242-outcomes.tsv`.
  Rules: row_key set and order equal the findings table; outcome in {closed, proposed, reopened, owner}; evidence not
  empty; proposed evidence holds file:line, change, acceptance test; owner note holds one question ending in "?".
- **Count line** (research.md D1): folder, iterations, effort, cells, cells with >= 1 call, calls, ok, direct ok.
  Rule: per folder only, never summed across folders for a claim.
- **Rule entry** (rules file): number, imperative line, `Why:` line, `From:` line (<= 3 ids or a count).
- State: findings row -> judged -> outcome line committed (in batches of <= 25).
