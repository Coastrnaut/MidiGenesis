# Quickstart validation: RP-143

Run from C:/GIT/MidiGenesis with Python `-I` (checker in the scratchpad `redteam-c06/check.py`):

1. `redteam-C06.json` parses, `rp == "RP-143"`, 4 reason objects.
2. Every JSONL line in `search-log-redteam-C06.jsonl` parses; >= 8 distinct queries per reason; each query is in `preregistered_queries` (or source openalex-title).
3. CSV header equals the contract; stance/decision values in their sets; >= 15 rows screened per query (or all hits).
4. For each evidence entry: `pdf_path` exists and its sha256 equals `cache_sha256`; `quote` has < 15 words.
5. Each reason has a verdict in {stands, narrow, concede, drop} and non-empty `proposed_wording`.
Expected: checker prints OK.
