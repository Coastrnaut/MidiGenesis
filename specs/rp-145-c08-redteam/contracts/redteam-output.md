# Contract: red-team outputs (RP-145)

1. `docs/lab/paper/evidence/literature/redteam-C08.json`: one JSON object, UTF-8, LF, indent=1, fields per data-model.md RedTeam; every evidence quote under 15 words; every evidence pdf_path exists and its sha256 matches cache_sha256.
2. `docs/lab/paper/evidence/literature/search-log-redteam-C08.jsonl`: one SearchCall per line; every preregistered query appears at least once.
3. `docs/lab/paper/evidence/literature/screening-redteam-C08.csv`: header `work_key,title,year,reason,stance,decision,exclusion_reason`; every included evidence work_key appears with decision=include.
