# Contract: red-team output files (RP-157)

- `docs/lab/paper/evidence/literature/redteam-C20.json`: one JSON object with the RedteamC20 schema in ../data-model.md; indent=1; UTF-8; LF.
- `docs/lab/paper/evidence/literature/search-log-redteam-C20.jsonl`: one SearchCall object per line.
- `docs/lab/paper/evidence/literature/screening-redteam-C20.csv`: header `work_key,title,year,reason,stance,decision,exclusion_reason`.
Consumers: RP-137 (C20 argument) must answer every reason's `must_answer` and `audit` finding.
