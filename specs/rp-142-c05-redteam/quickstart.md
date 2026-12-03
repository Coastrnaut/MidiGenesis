# Quickstart validation: RP-142

Run from C:/GIT/MidiGenesis with Python `-I`:

1. `redteam-C05.json` parses; `rp == "RP-142"`; four reasons.
2. Every JSONL line in `search-log-redteam-C05.jsonl` parses; at least 8 calls per reason; each query is in
   `preregistered_queries`.
3. CSV header equals the contract; stance/decision values in their sets; at least 15 rows screened per call (or all hits).
4. For each evidence entry: `pdf_path` exists and its sha256 equals `cache_sha256`; `quote` has fewer than 15 words.
5. Each reason has a verdict in {stands, narrow, concede, drop} and non-empty `proposed_wording`.
6. `git status` shows no change to lit/C05.json caused by this feature (compare with the other agent's edits only).
Expected: all checks pass (a checker script in the scratchpad `redteam-c05/check.py` prints OK).
