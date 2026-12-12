# Data model: RP-251

- **Findings row** (input, read-only): row_key (unique), reader, source_path, lines, summary, subtype (c-none),
  rationale, reopen_if, analysis_question, would_change_if.
- **Outcome row** (output): row_key (same as input, same order), outcome in {closed, proposed, reopened, owner},
  evidence (file:line, commit, blob id or recorded result), note (gap, moved line, or owner question).
  Rule: proposed rows name file:line, change and acceptance test; owner rows give the exact question.
- **Rule** (output): number, imperative line, Why, From (at most 3 row_keys or a count).
