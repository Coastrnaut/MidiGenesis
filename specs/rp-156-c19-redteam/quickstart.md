# Quickstart validation: RP-156

Run from the repo root in Git Bash.

1. JSON parses and has 4 reasons with valid verdicts:
   `python -I -c "import json;d=json.load(open('docs/lab/paper/evidence/literature/redteam-C19.json',encoding='utf-8'));assert len(d['reasons'])==4 and all(r['verdict'] in ('stands','narrow','concede','drop') for r in d['reasons'])"`
2. Search log lines parse and carry rp RP-156; each reason has >= 8 distinct queries.
3. Screening CSV has the 7 columns; base-rate counts in the JSON match CSV counts per reason.
4. sha256 of every evidence `pdf_path` matches `cache_sha256`; every quote < 15 words.
5. Docs checks: `ctest --preset windows-msvc-release -R "^(governance|docs)\."` (lead-run; optional here).
Expected: all assertions pass; `git status --short` shows only the spec dir and the three redteam lit files as new.
