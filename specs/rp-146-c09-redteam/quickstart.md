# Quickstart validation: RP-146

Run from C:/GIT/MidiGenesis with Python `-I`:

1. `python -I -c "import json;d=json.load(open('docs/lab/paper/evidence/literature/redteam-C09.json',encoding='utf-8'));assert d['rp']=='RP-146' and len(d['reasons'])==4"`
2. Every JSONL line in `search-log-redteam-C09.jsonl` parses; >= 8 distinct queries per reason; each query is in `preregistered_queries`; screened per query >= 15.
3. CSV header equals the contract; stance/decision values in their sets.
4. For each evidence entry: `pdf_path` exists and its sha256 equals `cache_sha256`; `quote` has < 15 words; work_key is an include row in the CSV.
5. Each reason has a verdict in {stands, narrow, concede, drop} and non-empty `proposed_wording`.
Expected: the scratchpad checker prints OK.
