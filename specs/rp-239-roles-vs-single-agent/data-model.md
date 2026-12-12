# Data model: RP-239

- Findings row (input, read-only): docs/lab/paper/findings/RP-239.tsv; key `row_key`; 42 rows.
- Outcome line: docs/lab/paper/findings/RP-239-outcomes.tsv; columns `row_key outcome evidence note` (tab);
  outcome in {closed, proposed, reopened, owner}; one line per findings row; evidence non-empty; the note starts with the child id (RP-331, RP-332 or "dropped"); owner notes name Q1 or Q2;
  proposed evidence names file:line, change, acceptance test.
- Rule: docs/lab/paper/rules/RP-239-roles-vs-single-agent.md; numbered imperative line, `Why:` one line, `From:` at most 3
  row_keys or RP ids, or a count.
- Status: specs/rp-239-roles-vs-single-agent/status.md; counts (sum 42), asks, owner questions, rules path and count,
  last commit.
