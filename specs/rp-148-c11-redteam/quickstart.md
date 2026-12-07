# Quickstart / validation: RP-148

1. `python -I -c "import json;json.load(open('docs/lab/paper/evidence/literature/redteam-C11.json',encoding='utf-8'))"` parses.
2. Every line of `search-log-redteam-C11.jsonl` parses and has keys ts, rp, reason, source, query, hits, screened; each preregistered query appears; screened >= 15 per query (summed over its pages) unless hits < 15.
3. `screening-redteam-C11.csv` has the 7 columns; stance/decision in allowed sets; exclude rows have a reason.
4. For each evidence entry, `sha256(pdf_path)` equals `cache_sha256`; quote has < 15 words.
5. Each reason has verdict in {stands, narrow, concede, drop}, proposed_wording and must_answer; base_rate covers R1..R4 and claim.
6. `git status --short` shows changes only in the spec dir and the three lit/*redteam-C11* files (docs/pdf is gitignored); `.specify/feature.json` unchanged.
