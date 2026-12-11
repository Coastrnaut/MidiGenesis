# Data model: RP-224

- **Target doc**: id (T1..T11), path, size in words, blocker (RP-223 wave and RP-235), state (waiting, ready, rewritten,
  reviewed, passed).
- **Baseline row** (`baseline.tsv`, tab-separated, one header line naming the commit): target, path, lines, words,
  sentences_over_30_words, regex_like_items, regex_like_in_quoted_code, distinct_abbreviations, abbreviations_without_nearby_definition.
- **Checklist item**: number, check text, how to answer (yes/no by reading).
- **Review record**: doc, commit, reviewer, result (PASS or FAIL), failed check numbers, reasons, diff-review result.
- **Glossary term**: term, definition (one or two sentences), docs using it, note (for example two meanings).

State changes for a target doc: waiting (blockers open) -> ready (RP-223 last wave and RP-235 landed) -> rewritten ->
reviewed -> passed (checklist yes on every item, reader PASS, diff review 0 changes). A FAIL returns it to rewritten.
