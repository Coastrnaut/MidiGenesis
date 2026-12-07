# Research: MG-928

## R1 Mentions without regular expressions
- Decision: a hand-written scanner reproduces `mentions` (metre forms with `(?<![\w/])`/`(?![\w/])`, `_KEY_RE` with its
  alternation and backtracking order, longest-first number words at word boundaries, `\b\d+\b`, genre words with
  `(?<![\w-])`, section words with `\b`), case-insensitive where the Python uses `re.I`.
- Rationale: `std::regex` (ECMAScript) has no lookbehind; long alternations risk deep recursion.
- Alternatives: std::regex with emulated lookbehind (fragile); a regex library (new dependency, rejected).
- Note: Python `\w` is Unicode; the committed briefs and paraphrases are ASCII, so ASCII word classes give the same
  matches. Non-ASCII bytes are treated as word characters (letters are the only non-ASCII seen in English prose).

## R2 Tempo stated check
- Decision: hand-coded too: `\b(V|words(V)) ?(BPM|bpm|beats per minute)\b` or `\btempo (of )?V\b`, case-insensitive.

## R3 Batch through the single command
- Decision: the batch calls `studio::run` in process with `theory key --input FILE --mode M --profile E
  [--bass-weight W] --json` for each file and copies `result.key`; errors keep the single call's code.
- Rationale: "batch rows equal one-by-one calls" holds by construction; the loaders (MGL, SMF, project) stay one path.
- Alternatives: loading files directly (duplicates the input dispatch of run()).

## R4 Equivalence
- Decision: run the Python helpers (`validity.mentions`, `audit_paraphrase`, `plan_fields`, `compare`, e52's
  `correct`) with `python -I` on D/P inputs once, commit the outputs as goldens, and compare the C++ results with them in
  the core test. The audit of the committed set is pinned as "0 problems" (the Python check passes on main).
