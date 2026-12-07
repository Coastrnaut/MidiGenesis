# Contract: red-team output files (RP-143)

- `docs/lab/paper/evidence/literature/redteam-C06.json`: one JSON object with the RedteamC06 schema in ../data-model.md; indent=1; UTF-8; LF.
- `docs/lab/paper/evidence/literature/search-log-redteam-C06.jsonl`: one SearchCall object per line.
- `docs/lab/paper/evidence/literature/screening-redteam-C06.csv`: header `work_key,title,year,reason,stance,decision,exclusion_reason`.
Consumers: RP-123 (C06 argument) must answer every reason's `must_answer` and `audit` finding.
