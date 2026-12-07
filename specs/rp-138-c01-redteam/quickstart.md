# Quickstart validation: RP-138

Run from the repository root (Git Bash):

1. Parse check: `python -I -c "import json;json.load(open('docs/lab/paper/evidence/literature/redteam-C01.json',encoding='utf-8'))"` exits 0.
2. Query count: each of R1..R4 has >=8 distinct OpenAlex queries in `search-log-redteam-C01.jsonl`, each matching a preregistered query in spec.md.
3. Screening: every logged query screened min(15, hits) works; CSV header matches the contract; stance/decision values in the allowed sets.
4. Base rate: per-reason counts in `redteam-C01.json` equal CSV counts.
5. Evidence: for every evidence entry, `sha256sum <pdf_path>` equals `cache_sha256`; quote has <15 words; a CSV include row exists.
6. Verdicts: every reason has verdict in {stands, narrow, concede, drop} and non-empty proposed_wording and must_answer.
7. Scope: `git status --short` shows changes only in the spec directory and the three red-team lit files (PDF cache is gitignored).
