# Quickstart validation: RP-149

1. `python -I -c "import json;json.load(open('docs/lab/paper/evidence/literature/redteam-C12.json',encoding='utf-8'))"` parses.
2. Every line of `docs/lab/paper/evidence/literature/search-log-redteam-C12.jsonl` parses; >= 8 distinct queries per reason; rp RP-149.
3. `screening-redteam-C12.csv` has the 7 columns; stance/decision values in the allowed sets; every exclude has a reason;
   >= 15 rows screened per query (counted from the log's `screened`).
4. For each evidence entry, recompute sha256 of `pdf_path` and compare to `cache_sha256`; quote has < 15 words.
5. Each reason has verdict in {stands, narrow, concede, drop}, non-empty proposed_wording and must_answer.
6. `ctest --preset windows-msvc-release -R "^(governance|docs)\."` is not required (no governed files changed), but
   `git status --short` must show changes only in the allowed write-set.
