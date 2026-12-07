# Quickstart validation: RP-141

Run from C:/GIT/MidiGenesis with Python `-I`:

1. `python -I -c "import json;d=json.load(open('docs/lab/paper/evidence/literature/redteam-C04.json',encoding='utf-8'));assert d['rp']=='RP-141' and len(d['reasons'])==4"`
2. Every JSONL line in `search-log-redteam-C04.jsonl` parses; >= 8 calls per reason; each query is in `preregistered_queries`.
3. CSV header equals the contract; stance/decision values in their sets; >= 15 rows screened per call (or all hits).
4. For each evidence entry: `pdf_path` exists and its sha256 equals `cache_sha256`; `quote` has < 15 words.
5. Each reason has a verdict in {stands, narrow, concede, drop} and non-empty `proposed_wording`.
Expected: all checks pass (a checker script in the scratchpad prints OK).
